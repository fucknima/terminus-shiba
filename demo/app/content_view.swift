import SwiftUI
import UIKit
import UniformTypeIdentifiers
import CryptoKit
import ActivityKit
import AVFoundation
import Darwin

// MARK: - Live log store

/// One row of the on-screen log.  Consecutive RC-call lines that share the
/// same call name (the overlay build issues well over a thousand of them)
/// collapse into a single row with a count, so the console stays readable
/// while every distinct step remains visible.
struct LogRow: Identifiable {
    enum Kind {
        case header
        case step
        case normal
        case dim
        case success
        case failure
    }

    let id: Int
    var text: String
    var count: Int
    var kind: Kind
    var group: String?
}

final class LogStore: ObservableObject {
    @Published private(set) var rows: [LogRow] = []

    private let lock = NSLock()
    private var pending: [String] = []
    private var flushScheduled = false
    private var nextID = 1

    /// Clears the console and writes a session header, e.g. "── 放二狗出去 ──".
    func begin(_ title: String) {
        lock.lock()
        pending.removeAll()
        flushScheduled = false
        lock.unlock()
        rows = [LogRow(id: nextID, text: "── \(title) ──", count: 1,
                       kind: .header, group: nil)]
        nextID += 1
    }

    /// Appends a log line from any thread; lines are merged on the main queue.
    func append(_ line: String) {
        let clean = line.trimmingCharacters(in: .whitespacesAndNewlines)
        guard !clean.isEmpty else { return }
        lock.lock()
        pending.append(clean)
        let schedule = !flushScheduled
        if schedule { flushScheduled = true }
        lock.unlock()
        if schedule {
            DispatchQueue.main.async { [weak self] in self?.flush() }
        }
    }

    /// Synthetic progress marker for one step of the current session.
    func step(_ text: String) {
        append("▸ " + text)
    }

    func plainText() -> String {
        rows.map { row in
            row.count > 1 ? "\(row.text)  ×\(row.count)" : row.text
        }.joined(separator: "\n")
    }

    private func flush() {
        lock.lock()
        let batch = pending
        pending.removeAll()
        flushScheduled = false
        lock.unlock()
        guard !batch.isEmpty else { return }
        var copy = rows
        for line in batch {
            Self.merge(line, into: &copy, nextID: &nextID)
        }
        if copy.count > 700 {
            copy.removeFirst(copy.count - 700)
        }
        rows = copy
    }

    private static func classify(_ line: String)
        -> (kind: LogRow.Kind, group: String?, text: String) {
        if line.hasPrefix("▸ ") {
            return (.step, nil, line)
        }
        if let range = line.range(of: "RC DUO CALL call=") {
            let rest = line[range.upperBound...]
            let name = rest.split(separator: " ").first.map(String.init) ?? ""
            if !name.isEmpty {
                return (.dim, "call:" + name,
                        "RC DUO CALL call=" + name)
            }
        }
        if let range = line.range(of: "RC DUO STATE_REPLY phase=") {
            let rest = line[range.upperBound...]
            let name = rest.split(separator: " ").first.map(String.init) ?? ""
            if !name.isEmpty {
                return (.dim, "state:" + name,
                        "RC DUO STATE_REPLY phase=" + name)
            }
        }
        let upper = line.uppercased()
        if upper.contains("FAIL") || line.contains("failed=") ||
            line.contains("error=") {
            return (.failure, nil, line)
        }
        if upper.contains("PASS") || upper.contains("COMPLETE") ||
            line.contains("verified=1") {
            return (.success, nil, line)
        }
        return (.normal, nil, line)
    }

    private static func merge(_ line: String, into rows: inout [LogRow],
                              nextID: inout Int) {
        let info = classify(line)
        if let group = info.group, let last = rows.last,
           last.group == group, last.kind == info.kind {
            rows[rows.count - 1].count += 1
            return
        }
        rows.append(LogRow(id: nextID, text: info.text, count: 1,
                           kind: info.kind, group: info.group))
        nextID += 1
    }
}


// MARK: - Background task keeper

/// Keeps the process alive briefly after the app leaves the foreground while a
/// user-initiated operation (manifest lookup, kernelcache download, 放/收
/// remote call) finishes.  All UIKit calls happen on the main thread.
final class BackgroundTaskKeeper: ObservableObject {
    private var task: UIBackgroundTaskIdentifier = .invalid

    func begin(_ name: String) {
        DispatchQueue.main.async { [weak self] in
            guard let self = self else { return }
            self.endOnMain()
            var id: UIBackgroundTaskIdentifier = .invalid
            id = UIApplication.shared.beginBackgroundTask(withName: name) { [weak self] in
                DispatchQueue.main.async { self?.expire(id) }
            }
            self.task = id
        }
    }

    func end() {
        DispatchQueue.main.async { [weak self] in self?.endOnMain() }
    }

    private func endOnMain() {
        if task != .invalid {
            UIApplication.shared.endBackgroundTask(task)
            task = .invalid
        }
    }

    private func expire(_ id: UIBackgroundTaskIdentifier) {
        if task == id && id != .invalid {
            UIApplication.shared.endBackgroundTask(id)
            task = .invalid
        }
    }
}

// MARK: - Silent-audio background keep-alive

/// Keeps the whole process running while the user leaves the app during a
/// long operation (kernelcache download or the 放/收 SpringBoard remote call).
/// The app declares UIBackgroundModes=audio and plays a one-second silent PCM
/// loop with .mixWithOthers, so the remote-call exception cycle with
/// SpringBoard keeps running and the Dynamic Island progress keeps updating.
final class BackgroundAudioKeepAlive {
    static let shared = BackgroundAudioKeepAlive()
    private var player: AVAudioPlayer?
    private var active = false

    func start() {
        DispatchQueue.main.async { [weak self] in
            guard let self = self else { return }
            if self.active {
                if self.player?.isPlaying != true { self.player?.play() }
                return
            }
            do {
                let session = AVAudioSession.sharedInstance()
                try session.setCategory(.playback, mode: .default,
                                        options: [.mixWithOthers])
                try session.setActive(true)
                if self.player == nil {
                    let url = FileManager.default.temporaryDirectory
                        .appendingPathComponent("shiba-keepalive.wav")
                    try Self.writeSilentWAV(to: url)
                    let p = try AVAudioPlayer(contentsOf: url)
                    p.numberOfLoops = -1
                    p.volume = 1.0
                    p.prepareToPlay()
                    self.player = p
                }
                self.player?.play()
                self.active = true
            } catch {
                self.active = false
            }
        }
    }

    func stop() {
        DispatchQueue.main.async { [weak self] in
            guard let self = self else { return }
            self.player?.stop()
            self.active = false
            try? AVAudioSession.sharedInstance().setActive(
                false, options: [.notifyOthersOnDeactivation])
        }
    }

    private static func writeSilentWAV(to url: URL) throws {
        let sampleRate: UInt32 = 8000
        let dataSize: UInt32 = sampleRate
        func le16(_ v: UInt16) -> Data {
            Data([UInt8(v & 0xff), UInt8((v >> 8) & 0xff)])
        }
        func le32(_ v: UInt32) -> Data {
            Data([UInt8(v & 0xff), UInt8((v >> 8) & 0xff),
                  UInt8((v >> 16) & 0xff), UInt8((v >> 24) & 0xff)])
        }
        var data = Data()
        data.append("RIFF".data(using: .ascii) ?? Data())
        data.append(le32(36 + dataSize))
        data.append("WAVE".data(using: .ascii) ?? Data())
        data.append("fmt ".data(using: .ascii) ?? Data())
        data.append(le32(16))
        data.append(le16(1))
        data.append(le16(1))
        data.append(le32(sampleRate))
        data.append(le32(sampleRate))
        data.append(le16(1))
        data.append(le16(8))
        data.append("data".data(using: .ascii) ?? Data())
        data.append(le32(dataSize))
        data.append(Data(repeating: 0x80, count: Int(dataSize)))
        try data.write(to: url, options: .atomic)
    }
}

// MARK: - Live Activity formatting helpers

enum ShibaActivity {
    static func content(progress: Double, downloaded: Int64, total: Int64,
                        speed: Double, status: String,
                        detail: String) -> KernelDownloadAttributes.ContentState {
        KernelDownloadAttributes.ContentState(
            progress: min(max(progress, 0), 1),
            downloaded: downloaded,
            total: total,
            speedBytesPerSecond: speed,
            status: status,
            detail: detail,
            updatedAt: Date())
    }

    static func mbText(_ bytes: Int64) -> String {
        String(format: "%.1f MB", Double(max(bytes, 0)) / 1048576.0)
    }

    static func speedText(_ bytesPerSecond: Double) -> String {
        let v = max(bytesPerSecond, 0)
        if v >= 1048576.0 {
            return String(format: "%.2f MB/s", v / 1048576.0)
        }
        if v >= 1024.0 {
            return String(format: "%.0f KB/s", v / 1024.0)
        }
        return String(format: "%.0f B/s", v)
    }

    static func downloadDetail(downloaded: Int64, total: Int64,
                               speed: Double) -> String {
        if total > 0 {
            return "\(mbText(downloaded)) / \(mbText(total)) · \(speedText(speed))"
        }
        return "\(mbText(downloaded)) · \(speedText(speed))"
    }
}

// MARK: - Kernel cache store (v8.0)

/// The exact-build kernelcache (~23 MB) is not bundled in the IPA.  The app
/// fetches the manifest from the GitHub release `kernelcaches`, matches the
/// running device (hw.machine + kern.osversion) and downloads that asset in a
/// background URLSession (with speed + Live Activity progress in the Dynamic
/// Island).  If the manifest has no entry for this device/build the user is
/// asked to find the file and import it via a UIDocumentPickerViewController.
/// Everything lands in Documents/kernelcache.<machine>-<build>, where the
/// KRW/KASLR code looks for it.
final class KernelCacheStore: NSObject, ObservableObject, URLSessionDownloadDelegate {
    static let shared = KernelCacheStore()
    static let sessionIdentifier = "com.forcequit.demo.kernelcache"
    static let minimumBytes: Int64 = 1 << 20
    static let manifestURL = URL(string:
        "https://github.com/fucknima/terminus-shiba/releases/download/kernelcaches/manifest.json")!
    static let downloadBase = URL(string:
        "https://github.com/fucknima/terminus-shiba/releases/download/kernelcaches/")!
    static let activityTitle = "二狗 · 内核缓存"
    static let pendingKey = "mugi.kernelcache.pending"

    struct ManifestEntry: Codable {
        let machine: String
        let build: String
        let file: String
        let size: Int64
        let sha256: String
    }

    struct Manifest: Codable {
        let schema: Int
        let caches: [ManifestEntry]
    }

    struct DownloadInfo: Equatable {
        var progress: Double
        var speedBytesPerSecond: Double
        var downloaded: Int64
        var total: Int64
    }

    enum State: Equatable {
        case missing
        case matching
        case importing
        case downloading(DownloadInfo)
        case ready(Int64)
        case unavailable(String)
        case failed(String)
    }

    @Published private(set) var state: State = .missing
    var backgroundCompletionHandler: (() -> Void)?

    private let bg = BackgroundTaskKeeper()
    private var session: URLSession?
    private var manifestSession: URLSession?
    private var task: URLSessionDownloadTask?
    private var manifestTask: URLSessionDataTask?
    private var pendingEntry: ManifestEntry?
    private var lastSampleDate: Date?
    private var lastSampleBytes: Int64 = 0
    private var speedEstimate: Double = 0
    private var liveActivity: Activity<KernelDownloadAttributes>?
    private var lastLiveUpdate = Date.distantPast

    var isReady: Bool {
        if case .ready = state { return true }
        return false
    }

    var isDownloading: Bool {
        if case .downloading = state { return true }
        return false
    }

    var isBusy: Bool {
        if case .matching = state { return true }
        if case .importing = state { return true }
        return isDownloading
    }

    static func sysctlString(_ name: String) -> String {
        var size = 0
        guard sysctlbyname(name, nil, &size, nil, 0) == 0, size > 0 else {
            return ""
        }
        var buffer = [CChar](repeating: 0, count: size + 1)
        guard sysctlbyname(name, &buffer, &size, nil, 0) == 0 else { return "" }
        return String(cString: buffer)
    }

    static var deviceMachine: String { sysctlString("hw.machine") }
    static var deviceBuild: String { sysctlString("kern.osversion") }
    static var localFileName: String {
        "kernelcache.\(deviceMachine)-\(deviceBuild)"
    }
    static var destinationURL: URL? {
        FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)
            .first?.appendingPathComponent(localFileName)
    }

    override init() {
        super.init()
        pendingEntry = Self.loadPending()
        refresh()
        ensureSession()
        adoptExistingTasks()
    }

    static func savePending(_ entry: ManifestEntry?) {
        if let entry = entry,
           let data = try? JSONEncoder().encode(entry) {
            UserDefaults.standard.set(data, forKey: pendingKey)
        } else {
            UserDefaults.standard.removeObject(forKey: pendingKey)
        }
    }

    static func loadPending() -> ManifestEntry? {
        guard let data = UserDefaults.standard.data(forKey: pendingKey) else {
            return nil
        }
        return try? JSONDecoder().decode(ManifestEntry.self, from: data)
    }

    private func ensureSession() {
        if session != nil { return }
        let config = URLSessionConfiguration.background(
            withIdentifier: Self.sessionIdentifier)
        config.sessionSendsLaunchEvents = true
        config.isDiscretionary = false
        config.allowsCellularAccess = true
        session = URLSession(configuration: config, delegate: self,
                             delegateQueue: nil)
    }

    /// Called from the app delegate's background-session relaunch hook so the
    /// same URLSession (same identifier) picks up the pending events.
    func adoptBackgroundEvents() {
        ensureSession()
        adoptExistingTasks()
    }

    private func adoptExistingTasks() {
        session?.getAllTasks { [weak self] tasks in
            guard let self = self else { return }
            guard let active = tasks.compactMap({ $0 as? URLSessionDownloadTask }).first else {
                return
            }
            let expected = active.countOfBytesExpectedToReceive
            DispatchQueue.main.async {
                guard !self.isDownloading, !self.isBusy, !self.isReady else { return }
                let entry = self.pendingEntry ?? Self.loadPending()
                self.pendingEntry = entry
                let total: Int64
                if let entry = entry {
                    total = entry.size
                } else {
                    total = expected > 0 ? expected : 0
                }
                let info = DownloadInfo(progress: 0, speedBytesPerSecond: 0,
                                        downloaded: 0, total: total)
                self.state = .downloading(info)
                self.startLiveActivity(total: total, resumed: true)
            }
        }
    }

    func refresh() {
        guard let dest = Self.destinationURL else { return }
        if let attrs = try? FileManager.default.attributesOfItem(atPath: dest.path),
           let size = (attrs[.size] as? NSNumber)?.int64Value,
           size >= Self.minimumBytes {
            if isBusy { return }
            state = .ready(size)
            return
        }
        if isBusy { return }
        switch state {
        case .failed:
            break
        case .unavailable:
            break
        default:
            state = .missing
        }
    }

    func startDownload() {
        if isBusy || isReady { return }
        let machine = Self.deviceMachine
        let build = Self.deviceBuild
        guard !machine.isEmpty, !build.isEmpty else {
            state = .failed("无法识别机型 / 系统版本")
            return
        }
        state = .matching
        bg.begin("shiba-kernel-manifest")
        BackgroundAudioKeepAlive.shared.start()
        let config = URLSessionConfiguration.ephemeral
        config.timeoutIntervalForRequest = 20
        config.timeoutIntervalForResource = 60
        let dataSession = URLSession(configuration: config)
        manifestSession = dataSession
        var request = URLRequest(url: Self.manifestURL)
        request.cachePolicy = .reloadIgnoringLocalCacheData
        manifestTask = dataSession.dataTask(with: request) { [weak self] data, response, error in
            guard let self = self else { return }
            let hint = "请检查网络；也可以自行寻找 kernelcache.\(machine)-\(build) 文件并用“从文件导入”。"
            if let error = error {
                DispatchQueue.main.async {
                    self.bg.end()
                    BackgroundAudioKeepAlive.shared.stop()
                    self.state = .failed("获取缓存清单失败：\(error.localizedDescription)。\(hint)")
                }
                return
            }
            let status = (response as? HTTPURLResponse)?.statusCode ?? 0
            if status != 200 {
                DispatchQueue.main.async {
                    self.bg.end()
                    BackgroundAudioKeepAlive.shared.stop()
                    self.state = .failed("获取缓存清单失败（HTTP \(status)）。\(hint)")
                }
                return
            }
            guard let data = data,
                  let manifest = try? JSONDecoder().decode(Manifest.self, from: data)
            else {
                DispatchQueue.main.async {
                    self.bg.end()
                    BackgroundAudioKeepAlive.shared.stop()
                    self.state = .failed("缓存清单格式无效。\(hint)")
                }
                return
            }
            guard let entry = manifest.caches.first(where: {
                $0.machine == machine && $0.build == build
            }) else {
                DispatchQueue.main.async {
                    self.bg.end()
                    BackgroundAudioKeepAlive.shared.stop()
                    self.state = .unavailable(
                        "清单里暂时没有 \(machine) / \(build) 的内核缓存，请自行寻找 kernelcache.\(machine)-\(build) 文件，然后用“从文件导入”选中它。")
                }
                return
            }
            DispatchQueue.main.async {
                self.bg.end()
                self.beginDownload(entry: entry)
            }
        }
        manifestTask?.resume()
    }

    private func beginDownload(entry: ManifestEntry) {
        ensureSession()
        pendingEntry = entry
        Self.savePending(entry)
        lastSampleDate = nil
        lastSampleBytes = 0
        speedEstimate = 0
        bg.begin("shiba-kernel-download")
        let info = DownloadInfo(progress: 0, speedBytesPerSecond: 0,
                                downloaded: 0, total: entry.size)
        state = .downloading(info)
        let url = Self.downloadBase.appendingPathComponent(entry.file)
        task?.cancel()
        let newTask = session?.downloadTask(with: url)
        task = newTask
        newTask?.resume()
        startLiveActivity(total: entry.size, resumed: false)
    }

    /// Called when the app moves to the background so the manifest lookup or
    /// the first part of the download keeps updating the Live Activity.
    func keepAliveInBackground() {
        if isBusy {
            bg.begin("shiba-kernel-download")
        } else if isDownloading {
            bg.begin("shiba-kernel-download")
        }
    }

    func reportImportUnavailable() {
        state = .failed("无法打开文件选择器，请再试一次")
    }

    func importFile(from url: URL) {
        state = .importing
        DispatchQueue.global(qos: .userInitiated).async { [weak self] in
            guard let self = self else { return }
            let scoped = url.startAccessingSecurityScopedResource()
            defer { if scoped { url.stopAccessingSecurityScopedResource() } }
            guard let dest = Self.destinationURL else {
                DispatchQueue.main.async {
                    self.state = .failed("找不到 Documents 目录")
                }
                return
            }
            do {
                let values = try url.resourceValues(forKeys: [.fileSizeKey])
                guard Int64(values.fileSize ?? 0) >= Self.minimumBytes else {
                    DispatchQueue.main.async {
                        self.state = .failed("文件太小，不是内核缓存（需要约 23 MB）")
                    }
                    return
                }
                try? FileManager.default.removeItem(at: dest)
                try FileManager.default.copyItem(at: url, to: dest)
            } catch {
                DispatchQueue.main.async {
                    self.state = .failed("导入失败：\(error.localizedDescription)")
                }
                return
            }
            self.publish(destination: dest, expectedSHA256: nil)
        }
    }

    private func publish(destination: URL, expectedSHA256: String?) {
        guard let attrs = try? FileManager.default.attributesOfItem(
                atPath: destination.path),
              let size = (attrs[.size] as? NSNumber)?.int64Value,
              size >= Self.minimumBytes else {
            DispatchQueue.main.async {
                self.pendingEntry = nil
                Self.savePending(nil)
                self.bg.end()
                BackgroundAudioKeepAlive.shared.stop()
                self.state = .failed("内核缓存文件无效")
                self.finishLiveActivity(status: "失败", detail: "内核缓存文件无效")
            }
            return
        }
        if let expected = expectedSHA256,
           let data = try? Data(contentsOf: destination, options: .mappedIfSafe) {
            let digest = SHA256.hash(data: data)
            let hex = digest.map { String(format: "%02x", $0) }.joined()
            if hex.lowercased() != expected.lowercased() {
                try? FileManager.default.removeItem(at: destination)
                DispatchQueue.main.async {
                    self.pendingEntry = nil
                    Self.savePending(nil)
                    self.bg.end()
                    BackgroundAudioKeepAlive.shared.stop()
                    self.state = .failed("SHA-256 不匹配：文件损坏或不是当前机型/版本的内核缓存，请重新下载或自行寻找正确文件导入")
                    self.finishLiveActivity(status: "校验失败", detail: "SHA-256 不匹配")
                }
                return
            }
        }
        DispatchQueue.main.async {
            self.pendingEntry = nil
            Self.savePending(nil)
            self.bg.end()
            BackgroundAudioKeepAlive.shared.stop()
            self.state = .ready(size)
            self.finishLiveActivity(status: "下载完成",
                                    detail: "内核缓存已就绪（\(ShibaActivity.mbText(size))）")
        }
    }

    // MARK: Live Activity (Dynamic Island)

    private static func isActive(_ activity: Activity<KernelDownloadAttributes>) -> Bool {
        if case .active = activity.activityState { return true }
        return false
    }

    private func startLiveActivity(total: Int64, resumed: Bool) {
        guard ActivityAuthorizationInfo().areActivitiesEnabled else { return }
        if let existing = Activity<KernelDownloadAttributes>.activities.first(where: {
            Self.isActive($0) && $0.attributes.title == Self.activityTitle
        }) {
            liveActivity = existing
            lastLiveUpdate = Date.distantPast
            return
        }
        let attributes = KernelDownloadAttributes(title: Self.activityTitle)
        let detail = total > 0
            ? "0.0 MB / \(ShibaActivity.mbText(total)) · 连接中…"
            : (resumed ? "恢复下载…" : "正在连接…")
        let contentState = ShibaActivity.content(
            progress: 0, downloaded: 0, total: total, speed: 0,
            status: resumed ? "继续下载…" : "开始下载…", detail: detail)
        do {
            liveActivity = try Activity.request(
                attributes: attributes,
                content: ActivityContent(state: contentState, staleDate: nil),
                pushType: nil)
        } catch {
            liveActivity = nil
        }
        lastLiveUpdate = Date.distantPast
    }

    private func updateLiveActivity(progress: Double, downloaded: Int64,
                                    total: Int64, speed: Double) {
        guard let activity = liveActivity else { return }
        let now = Date()
        if now.timeIntervalSince(lastLiveUpdate) < 1.0 && progress < 1.0 { return }
        lastLiveUpdate = now
        let detail = ShibaActivity.downloadDetail(downloaded: downloaded,
                                                  total: total, speed: speed)
        let contentState = ShibaActivity.content(
            progress: progress, downloaded: downloaded, total: total,
            speed: speed, status: "下载中…", detail: detail)
        Task { await activity.update(ActivityContent(state: contentState, staleDate: nil)) }
    }

    private func finishLiveActivity(status: String, detail: String) {
        guard let activity = liveActivity else { return }
        liveActivity = nil
        let contentState = ShibaActivity.content(
            progress: 1, downloaded: 0, total: 0, speed: 0,
            status: status, detail: detail)
        Task {
            await activity.end(ActivityContent(state: contentState, staleDate: nil),
                               dismissalPolicy: .after(Date().addingTimeInterval(4)))
        }
    }

    // MARK: URLSessionDownloadDelegate

    func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask,
                    didWriteData bytesWritten: Int64,
                    totalBytesWritten: Int64,
                    totalBytesExpectedToWrite: Int64) {
        let now = Date()
        if let last = lastSampleDate {
            let dt = now.timeIntervalSince(last)
            if dt >= 0.25 {
                let inst = Double(totalBytesWritten - lastSampleBytes) / dt
                speedEstimate = speedEstimate == 0 ? max(0, inst)
                    : speedEstimate * 0.6 + max(0, inst) * 0.4
                lastSampleDate = now
                lastSampleBytes = totalBytesWritten
            }
        } else {
            lastSampleDate = now
            lastSampleBytes = totalBytesWritten
        }
        let total = totalBytesExpectedToWrite > 0 ? totalBytesExpectedToWrite
            : (pendingEntry?.size ?? 0)
        let progress = total > 0 ? min(1.0, Double(totalBytesWritten) / Double(total)) : 0
        let info = DownloadInfo(progress: progress,
                                speedBytesPerSecond: speedEstimate,
                                downloaded: totalBytesWritten, total: total)
        let speed = speedEstimate
        DispatchQueue.main.async { [weak self] in
            guard let self = self else { return }
            if case .downloading = self.state {
                self.state = .downloading(info)
                self.updateLiveActivity(progress: progress,
                                        downloaded: totalBytesWritten,
                                        total: total, speed: speed)
            }
        }
    }

    func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask,
                    didFinishDownloadingTo location: URL) {
        guard let dest = Self.destinationURL else {
            DispatchQueue.main.async {
                self.bg.end()
                BackgroundAudioKeepAlive.shared.stop()
                self.state = .failed("找不到 Documents 目录")
                self.finishLiveActivity(status: "失败", detail: "找不到 Documents 目录")
            }
            return
        }
        do {
            try? FileManager.default.removeItem(at: dest)
            try FileManager.default.moveItem(at: location, to: dest)
            publish(destination: dest, expectedSHA256: pendingEntry?.sha256)
        } catch {
            DispatchQueue.main.async {
                self.pendingEntry = nil
                Self.savePending(nil)
                self.bg.end()
                BackgroundAudioKeepAlive.shared.stop()
                self.state = .failed("保存内核缓存失败：\(error.localizedDescription)")
                self.finishLiveActivity(status: "失败", detail: "保存内核缓存失败")
            }
        }
    }

    func urlSession(_ session: URLSession, task: URLSessionTask,
                    didCompleteWithError error: Error?) {
        guard let error = error else { return }
        DispatchQueue.main.async { [weak self] in
            guard let self = self else { return }
            if case .downloading = self.state {
                self.pendingEntry = nil
                Self.savePending(nil)
                self.bg.end()
                BackgroundAudioKeepAlive.shared.stop()
                self.state = .failed("下载失败：\(error.localizedDescription)。可重试，或自行寻找 kernelcache.\(Self.deviceMachine)-\(Self.deviceBuild) 后用“从文件导入”。")
                self.finishLiveActivity(status: "下载失败", detail: "可回到 App 重试")
            }
        }
    }

    func urlSessionDidFinishEvents(forBackgroundURLSession session: URLSession) {
        guard let handler = backgroundCompletionHandler else { return }
        backgroundCompletionHandler = nil
        DispatchQueue.main.async { handler() }
    }
}

/// Live Activity controller for the 放/收 remote-call flow so the Dynamic
/// Island shows step progress while the app is backgrounded.
final class PetLiveActivity: ObservableObject {
    private var activity: Activity<KernelDownloadAttributes>?
    private var lastUpdate = Date.distantPast

    func start(title: String, progress: Double, status: String, detail: String) {
        guard ActivityAuthorizationInfo().areActivitiesEnabled else { return }
        let attributes = KernelDownloadAttributes(title: title)
        let state = ShibaActivity.content(progress: progress, downloaded: 0,
                                          total: 0, speed: 0, status: status,
                                          detail: detail)
        do {
            activity = try Activity.request(
                attributes: attributes,
                content: ActivityContent(state: state, staleDate: nil),
                pushType: nil)
        } catch {
            activity = nil
        }
        lastUpdate = Date.distantPast
    }

    func update(progress: Double, status: String, detail: String) {
        guard let activity = activity else { return }
        let now = Date()
        if now.timeIntervalSince(lastUpdate) < 0.4 && progress < 1.0 { return }
        lastUpdate = now
        let state = ShibaActivity.content(progress: progress, downloaded: 0,
                                          total: 0, speed: 0, status: status,
                                          detail: detail)
        Task { await activity.update(ActivityContent(state: state, staleDate: nil)) }
    }

    func end(status: String, detail: String) {
        guard let activity = activity else { return }
        self.activity = nil
        let state = ShibaActivity.content(progress: 1, downloaded: 0, total: 0,
                                          speed: 0, status: status, detail: detail)
        Task {
            await activity.end(ActivityContent(state: state, staleDate: nil),
                               dismissalPolicy: .after(Date().addingTimeInterval(4)))
        }
    }
}

/// Presents a UIDocumentPickerViewController (UIKit) over the top-most view
/// controller; the picker copies the chosen file into the app sandbox.
final class KernelImportPresenter: NSObject, UIDocumentPickerDelegate {
    static let shared = KernelImportPresenter()
    private var onPick: ((URL) -> Void)?

    @discardableResult
    func present(onPick: @escaping (URL) -> Void) -> Bool {
        guard let top = Self.topViewController() else { return false }
        self.onPick = onPick
        let picker = UIDocumentPickerViewController(
            forOpeningContentTypes: [UTType.item], asCopy: true)
        picker.delegate = self
        picker.allowsMultipleSelection = false
        picker.shouldShowFileExtensions = true
        top.present(picker, animated: true)
        return true
    }

    func documentPicker(_ controller: UIDocumentPickerViewController,
                        didPickDocumentsAt urls: [URL]) {
        if let url = urls.first, let handler = onPick {
            onPick = nil
            handler(url)
        }
    }

    func documentPickerWasCancelled(_ controller: UIDocumentPickerViewController) {
        onPick = nil
    }

    private static func topViewController() -> UIViewController? {
        let scenes = UIApplication.shared.connectedScenes
            .compactMap { $0 as? UIWindowScene }
        let windows = scenes.flatMap { $0.windows }
        let window = windows.first { $0.isKeyWindow } ?? windows.first
        var controller = window?.rootViewController
        while let presented = controller?.presentedViewController {
            controller = presented
        }
        return controller
    }
}

struct ContentView: View {
    // Step numbers match DemoPhase in bridging_header.h.
    private enum Phase: Int {
        case idle = 0
        case kaslr = 1
        case krw = 2
        case find = 3
        case takeOver = 4
        case remoteTest = 5
        case window = 6
        case image = 7
        case animation = 8
        case restore = 9
        case done = 10
        case failed = 11
    }

    private struct Step: Identifiable {
        let number: Int
        let title: String
        var id: Int { number }
    }

    private struct Feature: Identifiable {
        let icon: String
        let text: String
        var id: String { text }
    }

    private enum StepState: Equatable {
        case pending
        case current
        case completed
        case failed
    }

    private static let steps: [Step] = [
        Step(number: 1, title: "解析内核滑动 (KASLR)"),
        Step(number: 2, title: "初始化内核读写"),
        Step(number: 3, title: "查找 SpringBoard 进程"),
        Step(number: 4, title: "接管 SpringBoard 线程"),
        Step(number: 5, title: "远程调用测试"),
        Step(number: 6, title: "搭建二狗窗口"),
        Step(number: 7, title: "载入二狗图集与物理影片"),
        Step(number: 8, title: "植入点击互动"),
        Step(number: 9, title: "恢复现场并完成"),
    ]

    private static let stopSteps: [Step] = [
        Step(number: 1, title: "查找 SpringBoard 进程"),
        Step(number: 2, title: "接管 SpringBoard 线程"),
        Step(number: 3, title: "远程调用测试"),
        Step(number: 4, title: "收起二狗并移除互动"),
        Step(number: 5, title: "恢复现场并完成"),
    ]

    private static let features: [Feature] = [
        Feature(icon: "figure.walk",
                text: "慢走、小跑、奔跑，时不时坐下嗅一嗅"),
        Feature(icon: "sparkles",
                text: "图标大小，90 秒随机巡遍整块屏幕"),
        Feature(icon: "hand.tap.fill",
                text: "轻点二狗：单击/双击头顶冒俏皮话"),
        Feature(icon: "iphone.slash",
                text: "住进 SpringBoard，关掉 App 也不停"),
    ]

    private static let accent = Color(red: 0.94, green: 0.52, blue: 0.16)

    private static let appVersion: String =
        Bundle.main.object(forInfoDictionaryKey: "CFBundleShortVersionString")
            as? String ?? "7.15"
    private static let buildNumber: String =
        Bundle.main.object(forInfoDictionaryKey: "CFBundleVersion")
            as? String ?? "85"

    @AppStorage("mugi.pet.running") private var petRunning = false
    @AppStorage("mugi.pet.boot") private var petBoot: Double = 0
    @AppStorage("mugi.pet.sbpid") private var petSBPID: Int = 0
    @Environment(\.scenePhase) private var scenePhase
    @Environment(\.colorScheme) private var colorScheme
    @StateObject private var log = LogStore()
    @StateObject private var kernelCache = KernelCacheStore.shared
    @State private var phase: Phase = .idle
    @State private var lastStep: Int = 0
    @State private var stopStep: Int = 0
    @State private var stopping = false
    @State private var stopFailed = false
    @StateObject private var taskKeeper = BackgroundTaskKeeper()
    @StateObject private var petActivity = PetLiveActivity()

    // MARK: - Derived state

    private var isRunningSteps: Bool {
        phase.rawValue >= 1 && phase.rawValue <= 9
    }

    private var runCurrentStep: Int {
        if phase == .failed { return lastStep }
        if isRunningSteps { return phase.rawValue }
        return 0
    }

    private var runTitle: String {
        switch phase {
        case .kaslr: return "正在解析内核滑动…"
        case .krw: return "正在初始化内核读写…"
        case .find: return "正在查找 SpringBoard…"
        case .takeOver: return "正在接管 SpringBoard 线程…"
        case .remoteTest: return "正在远程调用测试…"
        case .window: return "正在搭建二狗窗口…"
        case .image: return "正在准备二狗图集与素材…"
        case .animation: return "正在写入行为与互动…"
        case .restore: return "正在恢复现场…"
        default: return "准备中…"
        }
    }

    private var statusColor: Color {
        if stopping || isRunningSteps { return Self.accent }
        if stopFailed || phase == .failed { return .red }
        if petRunning { return .green }
        return .secondary
    }

    private var statusText: String {
        if stopping { return "正在收走二狗…" }
        if isRunningSteps { return "正在把二狗送出去…" }
        if stopFailed { return "收走没成功，可以再试一次" }
        if phase == .failed { return "这次没成功，建议重启后再试" }
        if petRunning { return "正在桌面上自由活动" }
        return "在 App 里待命中"
    }

    private func stepState(for step: Int, current: Int,
                           failed: Bool) -> StepState {
        if current == 0 { return .pending }
        if step < current { return .completed }
        if step == current { return failed ? .failed : .current }
        return .pending
    }

    private func color(for state: StepState) -> Color {
        switch state {
        case .current: return .primary
        case .completed: return .secondary
        case .failed: return .red
        case .pending: return Color.secondary.opacity(0.5)
        }
    }

    // MARK: - Theme

    private var headerBackground: [Color] {
        if colorScheme == .dark {
            return [Color(red: 0.25, green: 0.18, blue: 0.12),
                    Color(red: 0.14, green: 0.09, blue: 0.06)]
        }
        return [MugiBadge.creamTop, MugiBadge.creamBottom]
    }

    private var headerForeground: Color {
        colorScheme == .dark
            ? Color(red: 1.0, green: 0.94, blue: 0.86)
            : Color(red: 0.24, green: 0.12, blue: 0.05)
    }

    private var headerSecondary: Color {
        colorScheme == .dark
            ? Color(red: 1.0, green: 0.85, blue: 0.68)
            : Color(red: 0.52, green: 0.32, blue: 0.16)
    }

    // MARK: - Building blocks

    private func card<Content: View>(@ViewBuilder content: () -> Content)
        -> some View {
        content()
            .padding(18)
            .frame(maxWidth: .infinity, alignment: .leading)
            .background(Color(uiColor: .secondarySystemBackground))
            .clipShape(RoundedRectangle(cornerRadius: 22, style: .continuous))
    }

    private func stepList(steps: [Step], current: Int,
                          failed: Bool) -> some View {
        VStack(alignment: .leading, spacing: 11) {
            ForEach(steps) { step in
                let st = stepState(for: step.number, current: current,
                                   failed: failed)
                HStack(spacing: 10) {
                    Text("\(step.number).")
                        .font(.system(.footnote, design: .monospaced))
                        .foregroundColor(color(for: st))
                        .frame(width: 22, alignment: .trailing)
                    Text(step.title)
                        .font(.subheadline)
                        .fontWeight(st == .current ? .semibold : .regular)
                        .foregroundColor(color(for: st))
                    Spacer(minLength: 0)
                    switch st {
                    case .completed:
                        Image(systemName: "checkmark.circle.fill")
                            .foregroundColor(.green)
                    case .current:
                        ProgressView().scaleEffect(0.75)
                    case .failed:
                        Image(systemName: "xmark.circle.fill")
                            .foregroundColor(.red)
                    case .pending:
                        EmptyView()
                    }
                }
            }
        }
    }

    private var header: some View {
        HStack(spacing: 14) {
            MugiBadge(size: 78)
            VStack(alignment: .leading, spacing: 6) {
                HStack(spacing: 8) {
                    Text("二狗")
                        .font(.title2.weight(.bold))
                        .foregroundColor(headerForeground)
                    Text("v\(Self.appVersion)")
                        .font(.caption.weight(.semibold))
                        .foregroundColor(Self.accent)
                        .padding(.horizontal, 8)
                        .padding(.vertical, 3)
                        .background(Self.accent.opacity(0.16))
                        .clipShape(Capsule())
                }
                HStack(spacing: 6) {
                    Circle().fill(statusColor).frame(width: 8, height: 8)
                    Text(statusText)
                        .font(.subheadline.weight(.medium))
                        .foregroundColor(headerSecondary)
                }
            }
            Spacer(minLength: 0)
        }
        .padding(16)
        .background(
            LinearGradient(colors: headerBackground,
                           startPoint: .topLeading,
                           endPoint: .bottomTrailing)
        )
        .clipShape(RoundedRectangle(cornerRadius: 26, style: .continuous))
        .overlay(
            RoundedRectangle(cornerRadius: 26, style: .continuous)
                .strokeBorder(Color.primary.opacity(colorScheme == .dark
                                                   ? 0.22 : 0.06),
                              lineWidth: 1))
    }

    private var featureGrid: some View {
        LazyVGrid(columns: [GridItem(.flexible(), spacing: 12),
                            GridItem(.flexible(), spacing: 12)],
                  spacing: 12) {
            ForEach(Self.features) { feature in
                VStack(alignment: .leading, spacing: 8) {
                    Image(systemName: feature.icon)
                        .font(.system(size: 17, weight: .semibold))
                        .foregroundColor(Self.accent)
                    Text(feature.text)
                        .font(.footnote)
                        .foregroundColor(.primary)
                        .fixedSize(horizontal: false, vertical: true)
                        .frame(maxWidth: .infinity, alignment: .leading)
                }
                .padding(14)
                .frame(maxWidth: .infinity, minHeight: 96,
                       alignment: .topLeading)
                .background(Color(uiColor: .secondarySystemBackground))
                .clipShape(RoundedRectangle(cornerRadius: 18,
                                            style: .continuous))
            }
        }
    }

    private func primaryButton(title: String, icon: String,
                               action: @escaping () -> Void) -> some View {
        Button(action: action) {
            HStack(spacing: 8) {
                Image(systemName: icon)
                Text(title)
                    .font(.headline)
            }
            .frame(maxWidth: .infinity)
            .padding(.vertical, 15)
        }
        .buttonStyle(.borderedProminent)
        .tint(Self.accent)
    }

    private var footer: some View {
        Text("二狗桌面柴犬 · v\(Self.appVersion) (\(Self.buildNumber))")
            .font(.caption2)
            .foregroundColor(.secondary)
            .frame(maxWidth: .infinity)
            .padding(.top, 4)
    }

    // MARK: - Live log console

    private var logConsole: some View {
        VStack(alignment: .leading, spacing: 8) {
            HStack(spacing: 8) {
                Image(systemName: "terminal")
                    .foregroundColor(Self.accent)
                Text("实时日志")
                    .font(.subheadline.weight(.semibold))
                Spacer(minLength: 0)
                Button {
                    UIPasteboard.general.string = log.plainText()
                } label: {
                    Label("复制", systemImage: "doc.on.doc")
                        .font(.caption)
                }
                .buttonStyle(.bordered)
                .controlSize(.mini)
            }
            ScrollViewReader { proxy in
                ScrollView {
                    LazyVStack(alignment: .leading, spacing: 2) {
                        ForEach(log.rows) { row in
                            HStack(alignment: .firstTextBaseline,
                                   spacing: 6) {
                                Text(row.text)
                                    .font(.system(size: 11,
                                                  weight: row.kind == .step
                                                      ? .semibold : .regular,
                                                  design: .monospaced))
                                    .foregroundColor(logColor(row.kind))
                                    .textSelection(.enabled)
                                    .fixedSize(horizontal: false,
                                               vertical: true)
                                if row.count > 1 {
                                    Text("×\(row.count)")
                                        .font(.system(size: 10,
                                                      weight: .semibold,
                                                      design: .monospaced))
                                        .foregroundColor(.secondary)
                                }
                            }
                            .frame(maxWidth: .infinity, alignment: .leading)
                            .id(row.id)
                        }
                    }
                    .padding(10)
                }
                .frame(height: 280)
                .background(Color(uiColor: .systemBackground))
                .clipShape(RoundedRectangle(cornerRadius: 14,
                                            style: .continuous))
                .overlay(
                    RoundedRectangle(cornerRadius: 14, style: .continuous)
                        .strokeBorder(Color.primary.opacity(0.08),
                                      lineWidth: 1))
                .onChange(of: log.rows.last?.id) { _, newID in
                    guard let newID = newID else { return }
                    proxy.scrollTo(newID, anchor: .bottom)
                }
            }
        }
        .padding(14)
        .frame(maxWidth: .infinity, alignment: .leading)
        .background(Color(uiColor: .secondarySystemBackground))
        .clipShape(RoundedRectangle(cornerRadius: 22, style: .continuous))
    }

    private func logColor(_ kind: LogRow.Kind) -> Color {
        switch kind {
        case .header: return Self.accent
        case .step: return Self.accent
        case .success: return .green
        case .failure: return .red
        case .dim: return .secondary
        case .normal: return .primary
        }
    }

    // MARK: - Kernel cache card

    private var kernelStatusText: String {
        switch kernelCache.state {
        case .missing: return "未就绪"
        case .matching: return "匹配中"
        case .importing: return "导入中"
        case .downloading: return "下载中"
        case .ready: return "已就绪"
        case .unavailable: return "需手动寻找"
        case .failed: return "失败"
        }
    }

    private var kernelStatusColor: Color {
        switch kernelCache.state {
        case .missing: return .orange
        case .matching: return Self.accent
        case .importing: return Self.accent
        case .downloading: return Self.accent
        case .ready: return .green
        case .unavailable: return .orange
        case .failed: return .red
        }
    }

    private var kernelCacheSection: some View {
        card {
            VStack(alignment: .leading, spacing: 10) {
                HStack(spacing: 8) {
                    Image(systemName: "internaldrive")
                        .foregroundColor(Self.accent)
                    Text("内核缓存")
                        .font(.headline)
                    Spacer(minLength: 0)
                    HStack(spacing: 5) {
                        Circle().fill(kernelStatusColor).frame(width: 7, height: 7)
                        Text(kernelStatusText)
                            .font(.caption.weight(.medium))
                            .foregroundColor(.secondary)
                    }
                }
                Text("按当前机型与系统版本（\(KernelCacheStore.deviceMachine) / \(KernelCacheStore.deviceBuild)）自动匹配内核缓存（约 23 MB），不再打包进 App；清单里没有的设备请自行寻找后用“从文件导入”。")
                    .font(.footnote)
                    .foregroundColor(.secondary)
                    .fixedSize(horizontal: false, vertical: true)
                switch kernelCache.state {
                case .matching:
                    HStack(spacing: 8) {
                        ProgressView()
                        Text("正在获取清单并匹配机型/版本…")
                            .font(.caption)
                            .foregroundColor(.secondary)
                    }
                case .importing:
                    HStack(spacing: 8) {
                        ProgressView()
                        Text("正在复制并校验内核缓存…")
                            .font(.caption)
                            .foregroundColor(.secondary)
                    }
                case .downloading(let info):
                    ProgressView(value: info.progress)
                    VStack(alignment: .leading, spacing: 3) {
                        HStack {
                            Text(String(format: "正在下载… %d%%", Int(info.progress * 100)))
                            Spacer(minLength: 0)
                            Text(ShibaActivity.speedText(info.speedBytesPerSecond))
                                .monospacedDigit()
                        }
                        .font(.caption.weight(.medium))
                        Text(ShibaActivity.downloadDetail(downloaded: info.downloaded,
                                                          total: info.total,
                                                          speed: info.speedBytesPerSecond))
                            .font(.caption2)
                            .foregroundColor(.secondary)
                            .monospacedDigit()
                        Text("可切到后台：进度与网速会同步显示在灵动岛。")
                            .font(.caption2)
                            .foregroundColor(.secondary)
                    }
                case .ready(let size):
                    Text(String(format: "内核缓存已就绪（%.1f MB）", Double(size) / 1048576.0))
                        .font(.caption)
                        .foregroundColor(.secondary)
                case .unavailable(let message):
                    Text(message)
                        .font(.caption)
                        .foregroundColor(.orange)
                        .fixedSize(horizontal: false, vertical: true)
                case .failed(let message):
                    Text(message)
                        .font(.caption)
                        .foregroundColor(.red)
                        .fixedSize(horizontal: false, vertical: true)
                case .missing:
                    Text("尚未下载。点“下载内核缓存”按机型/版本自动匹配；也可以把文件放进“文件”App → 我的 iPhone → 二狗，再点“从文件导入”。")
                        .font(.caption)
                        .foregroundColor(.secondary)
                        .fixedSize(horizontal: false, vertical: true)
                }
                HStack(spacing: 10) {
                    Button {
                        kernelCache.startDownload()
                    } label: {
                        Label("下载内核缓存", systemImage: "arrow.down.circle")
                            .font(.subheadline)
                    }
                    .buttonStyle(.bordered)
                    .disabled(kernelCache.isBusy || kernelCache.isReady)

                    Button {
                        let presented = KernelImportPresenter.shared.present { url in
                            kernelCache.importFile(from: url)
                        }
                        if !presented {
                            kernelCache.reportImportUnavailable()
                        }
                    } label: {
                        Label("从文件导入", systemImage: "doc.badge.plus")
                            .font(.subheadline)
                    }
                    .buttonStyle(.bordered)
                    .disabled(kernelCache.isBusy)
                }
            }
        }
    }

    // MARK: - Sections

    private var launchSection: some View {
        VStack(spacing: 16) {
            card {
                VStack(alignment: .leading, spacing: 8) {
                    Text("把二狗放到桌面上")
                        .font(.headline)
                    Text("二狗是一只卡通柴犬，直接住进 SpringBoard，不靠 App 驱动，关掉 App 也会继续玩。")
                        .font(.footnote)
                        .foregroundColor(.secondary)
                        .fixedSize(horizontal: false, vertical: true)
                }
            }
            kernelCacheSection
            featureGrid
            primaryButton(title: "放二狗出去", icon: "pawprint.fill") { run() }
                .disabled(petRunning || isRunningSteps || !kernelCache.isReady)
            if !kernelCache.isReady {
                Text("内核缓存就绪后才能放二狗出去。")
                    .font(.caption)
                    .foregroundColor(.secondary)
            }
        }
    }

    private var runningSection: some View {
        VStack(spacing: 14) {
            HStack(spacing: 10) {
                ProgressView()
                Text(runTitle)
                    .font(.headline)
                Spacer(minLength: 0)
            }
            card {
                stepList(steps: Self.steps, current: runCurrentStep,
                         failed: false)
            }
        }
    }

    private var failedSection: some View {
        VStack(spacing: 14) {
            card {
                stepList(steps: Self.steps, current: lastStep, failed: true)
            }
            primaryButton(title: "再试一次", icon: "arrow.clockwise") { run() }
        }
    }

    private var activeSection: some View {
        VStack(spacing: 16) {
            featureGrid
            primaryButton(title: "收走二狗", icon: "tray.and.arrow.down.fill") {
                stop()
            }
            .disabled(stopping)
        }
    }

    private var stoppingSection: some View {
        VStack(spacing: 14) {
            card {
                stepList(steps: Self.stopSteps, current: max(stopStep, 1),
                         failed: stopFailed)
            }
            if stopFailed {
                Text("收走失败，可再点一次。")
                    .font(.footnote)
                    .foregroundColor(.secondary)
                primaryButton(title: "再试一次收走",
                              icon: "arrow.clockwise") { stop() }
            }
        }
    }

    var body: some View {
        ScrollView {
            VStack(spacing: 16) {
                header
                if stopping || stopFailed {
                    stoppingSection
                } else if isRunningSteps {
                    runningSection
                } else if phase == .failed {
                    failedSection
                } else if petRunning {
                    activeSection
                } else {
                    launchSection
                }
                if !log.rows.isEmpty {
                    logConsole
                }
                footer
            }
            .padding(.horizontal, 16)
            .padding(.vertical, 12)
        }
        .background(Color(uiColor: .systemGroupedBackground))
        .navigationTitle("二狗")
        .navigationBarTitleDisplayMode(.inline)
        .onAppear {
            DemoSetLogSink { line in
                if let text = line {
                    log.append(text)
                }
            }
            kernelCache.refresh()
            refreshPetState()
            if CommandLine.arguments.contains("--auto-run") && !petRunning {
                DispatchQueue.main.asyncAfter(deadline: .now() + 0.5) {
                    run()
                }
            }
        }
        .onChange(of: scenePhase) { _, newPhase in
            if newPhase == .active {
                kernelCache.refresh()
                refreshPetState()
            } else if newPhase == .background {
                kernelCache.keepAliveInBackground()
                if isRunningSteps || stopping {
                    taskKeeper.begin("shiba-remote-call")
                }
            }
        }
    }

    // MARK: - Actions

    private func currentBootTime() -> Double {
        Date().timeIntervalSince1970 - ProcessInfo.processInfo.systemUptime
    }

    private func refreshPetState() {
        guard petRunning else { return }
        let boot = currentBootTime()
        let pid = Int(DemoCurrentSpringBoardPID())
        var stale = false
        if petBoot <= 0 {
            stale = true
        } else if abs(boot - petBoot) > 60.0 {
            stale = true
        } else if petSBPID > 1 && pid > 1 && pid != petSBPID {
            stale = true
        }
        if stale {
            petRunning = false
            petBoot = 0
            petSBPID = 0
            stopping = false
            stopFailed = false
            stopStep = 0
            lastStep = 0
            phase = .idle
        }
    }

    private func run() {
        guard !petRunning, !isRunningSteps, kernelCache.isReady else { return }
        phase = .kaslr
        lastStep = 1
        stopFailed = false
        log.begin("放二狗出去")
        log.step("步骤 1/9 · " + Self.steps[0].title)
        UIApplication.shared.isIdleTimerDisabled = true
        taskKeeper.begin("shiba-run")
        BackgroundAudioKeepAlive.shared.start()
        petActivity.start(title: "二狗 · 放二狗出去",
                          progress: 1.0 / 9.0,
                          status: "放二狗出去",
                          detail: "步骤 1/9 · " + Self.steps[0].title)
        RemoteCallRun { newPhase in
            DispatchQueue.main.async {
                if let mapped = Phase(rawValue: Int(newPhase.rawValue)) {
                    if mapped == .done {
                        UIApplication.shared.isIdleTimerDisabled = false
                        taskKeeper.end()
                        BackgroundAudioKeepAlive.shared.stop()
                        petActivity.end(status: "放二狗出去完成",
                                        detail: "二狗已在桌面上")
                        petBoot = currentBootTime()
                        petSBPID = Int(DemoCurrentSpringBoardPID())
                        petRunning = true
                        phase = .idle
                        lastStep = 0
                        return
                    }
                    if mapped == .failed {
                        UIApplication.shared.isIdleTimerDisabled = false
                        taskKeeper.end()
                        BackgroundAudioKeepAlive.shared.stop()
                        petActivity.end(status: "放二狗出去失败",
                                        detail: "回到 App 点“再试一次”")
                        phase = .failed
                        return
                    }
                    if mapped.rawValue >= 1 && mapped.rawValue <= 9 {
                        let title = Self.steps[mapped.rawValue - 1].title
                        if mapped.rawValue != lastStep {
                            log.step("步骤 \(mapped.rawValue)/9 · " + title)
                        }
                        lastStep = mapped.rawValue
                        petActivity.update(progress: Double(mapped.rawValue) / 9.0,
                                           status: "放二狗出去",
                                           detail: "步骤 \(mapped.rawValue)/9 · " + title)
                    }
                    phase = mapped
                }
            }
        }
    }

    private func stop() {
        guard petRunning, !stopping else { return }
        stopping = true
        stopFailed = false
        stopStep = 1
        log.begin("收走二狗")
        log.step("步骤 1/5 · " + Self.stopSteps[0].title)
        UIApplication.shared.isIdleTimerDisabled = true
        taskKeeper.begin("shiba-stop")
        BackgroundAudioKeepAlive.shared.start()
        petActivity.start(title: "二狗 · 收走二狗",
                          progress: 1.0 / 5.0,
                          status: "收走二狗",
                          detail: "步骤 1/5 · " + Self.stopSteps[0].title)
        RemoteCallStop({ step in
            DispatchQueue.main.async {
                let value = Int(step)
                if value >= 1 && value <= Self.stopSteps.count {
                    if value != stopStep {
                        log.step("步骤 \(value)/5 · " +
                            Self.stopSteps[value - 1].title)
                    }
                    stopStep = value
                    petActivity.update(progress: Double(value) / 5.0,
                                       status: "收走二狗",
                                       detail: "步骤 \(value)/5 · " +
                                           Self.stopSteps[value - 1].title)
                }
            }
        }, { ok in
            DispatchQueue.main.async {
                UIApplication.shared.isIdleTimerDisabled = false
                taskKeeper.end()
                BackgroundAudioKeepAlive.shared.stop()
                stopping = false
                if ok {
                    petActivity.end(status: "收走二狗完成",
                                    detail: "二狗已回到 App")
                    petRunning = false
                    petBoot = 0
                    petSBPID = 0
                    stopStep = 0
                    stopFailed = false
                } else {
                    petActivity.end(status: "收走失败",
                                    detail: "可回到 App 重试")
                    stopFailed = true
                }
            }
        })
    }
}

private struct MugiBadge: View {
    static let creamTop = Color(red: 1.0, green: 0.97, blue: 0.90)
    static let creamBottom = Color(red: 1.0, green: 0.88, blue: 0.72)

    @Environment(\.colorScheme) private var colorScheme
    var size: CGFloat = 78

    var body: some View {
        let corner = size * 0.24
        let fill = colorScheme == .dark
            ? [Color(red: 0.34, green: 0.24, blue: 0.16),
               Color(red: 0.18, green: 0.12, blue: 0.08)]
            : [Self.creamTop, Self.creamBottom]
        ZStack {
            RoundedRectangle(cornerRadius: corner, style: .continuous)
                .fill(LinearGradient(colors: fill,
                                     startPoint: .top, endPoint: .bottom))
            Image("MugiBadge")
                .resizable()
                .scaledToFit()
                .frame(width: size * 0.92, height: size * 0.92)
        }
        .frame(width: size, height: size)
        .clipShape(RoundedRectangle(cornerRadius: corner, style: .continuous))
        .overlay(
            RoundedRectangle(cornerRadius: corner, style: .continuous)
                .stroke(Color.orange.opacity(colorScheme == .dark
                                            ? 0.35 : 0.25), lineWidth: 1))
    }
}
