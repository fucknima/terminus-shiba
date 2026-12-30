import SwiftUI
import UIKit
import UniformTypeIdentifiers
import CryptoKit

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


// MARK: - Kernel cache store (v7.9)

/// The exact-build kernelcache (~23 MB) is no longer bundled in the IPA.
/// The app downloads it from the GitHub release (background URLSession) or
/// the user imports a copy; both land in Documents, where the KRW/KASLR code
/// looks for kernelcache.<machine>-<build>.
final class KernelCacheStore: NSObject, ObservableObject, URLSessionDownloadDelegate {
    static let shared = KernelCacheStore()
    static let fileName = "kernelcache.iPhone19,2-24A446"
    static let remoteURL = URL(string:
        "https://github.com/fucknima/terminus-shiba/releases/download/kernelcache-24A446/kernelcache.iPhone19.2-24A446")!
    static let expectedSHA256 =
        "ce84f1d4f833d8a92a08f82f24f1d89d990d6f380870f08b60627ef45f7f6b33"
    static let sessionIdentifier = "com.forcequit.demo.kernelcache"
    static let minimumBytes: Int64 = 1 << 20

    enum State: Equatable {
        case missing
        case downloading(Double)
        case ready(Int64)
        case failed(String)
    }

    @Published private(set) var state: State = .missing
    var backgroundCompletionHandler: (() -> Void)?

    private var session: URLSession?
    private var task: URLSessionDownloadTask?

    var isReady: Bool {
        if case .ready = state { return true }
        return false
    }

    var isDownloading: Bool {
        if case .downloading = state { return true }
        return false
    }

    static var destinationURL: URL? {
        FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)
            .first?.appendingPathComponent(fileName)
    }

    override init() {
        super.init()
        refresh()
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
    }

    func refresh() {
        guard let dest = Self.destinationURL else { return }
        if let attrs = try? FileManager.default.attributesOfItem(atPath: dest.path),
           let size = (attrs[.size] as? NSNumber)?.int64Value,
           size >= Self.minimumBytes {
            if case .downloading = state { return }
            state = .ready(size)
            return
        }
        if case .downloading = state { return }
        state = .missing
    }

    func startDownload() {
        if case .downloading = state { return }
        ensureSession()
        task?.cancel()
        state = .downloading(0)
        let newTask = session?.downloadTask(with: Self.remoteURL)
        task = newTask
        newTask?.resume()
    }

    func importFile(from url: URL) {
        let scoped = url.startAccessingSecurityScopedResource()
        defer { if scoped { url.stopAccessingSecurityScopedResource() } }
        guard let dest = Self.destinationURL else {
            state = .failed("找不到 Documents 目录")
            return
        }
        do {
            let data = try Data(contentsOf: url, options: .mappedIfSafe)
            guard data.count >= Int(Self.minimumBytes) else {
                state = .failed("文件太小，不是内核缓存")
                return
            }
            try data.write(to: dest, options: .atomic)
            publish(destination: dest)
        } catch {
            state = .failed(error.localizedDescription)
        }
    }

    private func publish(destination: URL) {
        guard let attrs = try? FileManager.default.attributesOfItem(
                atPath: destination.path),
              let size = (attrs[.size] as? NSNumber)?.int64Value,
              size >= Self.minimumBytes else {
            state = .failed("内核缓存文件无效")
            return
        }
        if let data = try? Data(contentsOf: destination, options: .mappedIfSafe) {
            let digest = SHA256.hash(data: data)
            let hex = digest.map { String(format: "%02x", $0) }.joined()
            if hex != Self.expectedSHA256 {
                try? FileManager.default.removeItem(at: destination)
                state = .failed("SHA-256 不匹配：不是 iPhone19,2 / 24A446 的内核缓存")
                return
            }
        }
        DispatchQueue.main.async { [weak self] in
            self?.state = .ready(size)
        }
    }

    // MARK: URLSessionDownloadDelegate

    func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask,
                    didWriteData bytesWritten: Int64,
                    totalBytesWritten: Int64,
                    totalBytesExpectedToWrite: Int64) {
        guard totalBytesExpectedToWrite > 0 else { return }
        let progress = min(1.0, max(0.0,
            Double(totalBytesWritten) / Double(totalBytesExpectedToWrite)))
        DispatchQueue.main.async { [weak self] in
            if case .some(.downloading) = self?.state {
                self?.state = .downloading(progress)
            }
        }
    }

    func urlSession(_ session: URLSession, downloadTask: URLSessionDownloadTask,
                    didFinishDownloadingTo location: URL) {
        guard let dest = Self.destinationURL else {
            DispatchQueue.main.async { self.state = .failed("找不到 Documents 目录") }
            return
        }
        do {
            try? FileManager.default.removeItem(at: dest)
            try FileManager.default.moveItem(at: location, to: dest)
            publish(destination: dest)
        } catch {
            DispatchQueue.main.async { self.state = .failed(error.localizedDescription) }
        }
    }

    func urlSession(_ session: URLSession, task: URLSessionTask,
                    didCompleteWithError error: Error?) {
        if let error = error {
            if case .downloading = state {
                DispatchQueue.main.async { [weak self] in
                    self?.state = .failed(error.localizedDescription)
                }
            }
        }
    }

    func urlSessionDidFinishEvents(forBackgroundURLSession session: URLSession) {
        guard let handler = backgroundCompletionHandler else { return }
        backgroundCompletionHandler = nil
        DispatchQueue.main.async { handler() }
    }
}

struct KernelFilePicker: UIViewControllerRepresentable {
    let onPick: (URL) -> Void

    func makeCoordinator() -> Coordinator { Coordinator(onPick: onPick) }

    func makeUIViewController(context: Context)
        -> UIDocumentPickerViewController {
        let picker = UIDocumentPickerViewController(
            forOpeningContentTypes: [.data], asCopy: true)
        picker.delegate = context.coordinator
        picker.allowsMultipleSelection = false
        return picker
    }

    func updateUIViewController(_ controller: UIDocumentPickerViewController,
                                context: Context) {}

    final class Coordinator: NSObject, UIDocumentPickerDelegate {
        let onPick: (URL) -> Void
        init(onPick: @escaping (URL) -> Void) { self.onPick = onPick }

        func documentPicker(_ controller: UIDocumentPickerViewController,
                            didPickDocumentsAt urls: [URL]) {
            if let url = urls.first { onPick(url) }
        }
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
                text: "轻点二狗：头顶冒一句俏皮话（三指各一套）"),
        Feature(icon: "iphone.slash",
                text: "住进 SpringBoard，关掉 App 也不停"),
    ]

    private static let accent = Color(red: 0.94, green: 0.52, blue: 0.16)

    private static let appVersion: String =
        Bundle.main.object(forInfoDictionaryKey: "CFBundleShortVersionString")
            as? String ?? "7.9"
    private static let buildNumber: String =
        Bundle.main.object(forInfoDictionaryKey: "CFBundleVersion")
            as? String ?? "79"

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
    @State private var showKernelImporter = false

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
        case .downloading: return "下载中"
        case .ready: return "已就绪"
        case .failed: return "失败"
        }
    }

    private var kernelStatusColor: Color {
        switch kernelCache.state {
        case .missing: return .orange
        case .downloading: return Self.accent
        case .ready: return .green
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
                Text("精确内核缓存（iPhone19,2 / 24A446，约 23 MB）不再打包进 App，首次使用前需下载或从“文件”导入。")
                    .font(.footnote)
                    .foregroundColor(.secondary)
                    .fixedSize(horizontal: false, vertical: true)
                switch kernelCache.state {
                case .downloading(let progress):
                    ProgressView(value: progress)
                    Text(String(format: "正在下载… %d%%", Int(progress * 100)))
                        .font(.caption)
                        .foregroundColor(.secondary)
                case .ready(let size):
                    Text(String(format: "内核缓存已就绪（%.1f MB）", Double(size) / 1048576.0))
                        .font(.caption)
                        .foregroundColor(.secondary)
                case .failed(let message):
                    Text(message)
                        .font(.caption)
                        .foregroundColor(.red)
                        .fixedSize(horizontal: false, vertical: true)
                case .missing:
                    Text("尚未下载。也可以把文件放进“文件”App → 我的 iPhone → 二狗，再点“从文件导入”。")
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
                    .disabled(kernelCache.isDownloading)

                    Button {
                        showKernelImporter = true
                    } label: {
                        Label("从文件导入", systemImage: "doc.badge.plus")
                            .font(.subheadline)
                    }
                    .buttonStyle(.bordered)
                    .disabled(kernelCache.isDownloading)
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
            }
        }
        .sheet(isPresented: $showKernelImporter) {
            KernelFilePicker { url in
                showKernelImporter = false
                kernelCache.importFile(from: url)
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
        guard !petRunning, !isRunningSteps else { return }
        phase = .kaslr
        lastStep = 1
        stopFailed = false
        log.begin("放二狗出去")
        log.step("步骤 1/9 · " + Self.steps[0].title)
        UIApplication.shared.isIdleTimerDisabled = true
        RemoteCallRun { newPhase in
            DispatchQueue.main.async {
                if let mapped = Phase(rawValue: Int(newPhase.rawValue)) {
                    if mapped == .done {
                        UIApplication.shared.isIdleTimerDisabled = false
                        petBoot = currentBootTime()
                        petSBPID = Int(DemoCurrentSpringBoardPID())
                        petRunning = true
                        phase = .idle
                        lastStep = 0
                        return
                    }
                    if mapped == .failed {
                        UIApplication.shared.isIdleTimerDisabled = false
                        phase = .failed
                        return
                    }
                    if mapped.rawValue >= 1 && mapped.rawValue <= 9 {
                        if mapped.rawValue != lastStep {
                            log.step("步骤 \(mapped.rawValue)/9 · " +
                                Self.steps[mapped.rawValue - 1].title)
                        }
                        lastStep = mapped.rawValue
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
        RemoteCallStop({ step in
            DispatchQueue.main.async {
                let value = Int(step)
                if value >= 1 && value <= Self.stopSteps.count {
                    if value != stopStep {
                        log.step("步骤 \(value)/5 · " +
                            Self.stopSteps[value - 1].title)
                    }
                    stopStep = value
                }
            }
        }, { ok in
            DispatchQueue.main.async {
                UIApplication.shared.isIdleTimerDisabled = false
                stopping = false
                if ok {
                    petRunning = false
                    petBoot = 0
                    petSBPID = 0
                    stopStep = 0
                    stopFailed = false
                } else {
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
