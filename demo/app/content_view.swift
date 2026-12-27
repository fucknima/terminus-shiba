import AVFoundation
import Combine
import SwiftUI
import UIKit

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

    private struct Step {
        let number: Int
        let title: String
    }

    private static let steps: [Step] = [
        Step(number: 1, title: "解析内核滑动 (KASLR)"),
        Step(number: 2, title: "初始化内核读写"),
        Step(number: 3, title: "查找 SpringBoard 进程"),
        Step(number: 4, title: "接管 SpringBoard 线程"),
        Step(number: 5, title: "远程调用测试"),
        Step(number: 6, title: "搭建柴犬窗口"),
        Step(number: 7, title: "放置柴犬图片"),
        Step(number: 8, title: "启动麦麦散步"),
        Step(number: 9, title: "恢复现场并完成"),
    ]

    private static let stopSteps: [Step] = [
        Step(number: 1, title: "查找 SpringBoard 进程"),
        Step(number: 2, title: "接管 SpringBoard 线程"),
        Step(number: 3, title: "远程调用测试"),
        Step(number: 4, title: "收起柴犬窗口"),
        Step(number: 5, title: "恢复现场并完成"),
    ]

    private enum StepState: Equatable {
        case pending
        case current
        case completed
        case failed
    }

    @State private var phase: Phase = .idle
    @State private var lastStep: Int = 0
    @State private var stopStep: Int = 0
    @State private var stopping = false
    @State private var stopped = false
    @State private var stopFailed = false

    private var isEnabled: Bool {
        phase == .idle || phase == .failed
    }

    private var runCurrentStep: Int {
        if phase == .failed { return lastStep }
        if phase.rawValue >= 1 && phase.rawValue <= 9 { return phase.rawValue }
        return 0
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
        case .pending: return Color.secondary.opacity(0.55)
        }
    }

    private func stepList(steps: [Step], current: Int,
                          failed: Bool) -> some View {
        VStack(alignment: .leading, spacing: 10) {
            ForEach(steps, id: \.number) { step in
                let st = stepState(for: step.number, current: current,
                                   failed: failed)
                HStack(spacing: 8) {
                    Text("\(step.number).")
                        .font(.system(.body, design: .monospaced))
                        .frame(width: 24, alignment: .trailing)
                    Text(step.title)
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
                .fontWeight(st == .current ? .semibold : .regular)
                .foregroundColor(color(for: st))
            }
        }
        .padding(.horizontal, 24)
        .frame(maxWidth: .infinity, alignment: .leading)
    }

    var body: some View {
        VStack(spacing: 16) {
            Spacer()
            if phase == .done {
                if stopped {
                    Text("柴犬已收走 ✅").font(.headline)
                    Text("现在可以手动退出 App（上滑或按 Home）。")
                        .font(.footnote)
                        .foregroundColor(.secondary)
                        .multilineTextAlignment(.center)
                        .padding(.horizontal, 24)
                } else {
                    Text("麦麦在屏幕上玩耍 🐶").font(.headline)
                    Button(action: stop) {
                        HStack(spacing: 8) {
                            if stopping {
                                ProgressView().scaleEffect(0.8)
                            }
                            Text(stopping ? "正在收走柴犬..." : "收走柴犬")
                        }
                    }
                    .disabled(stopping)
                    if stopping || stopFailed {
                        stepList(steps: Self.stopSteps,
                                 current: max(stopStep, 1),
                                 failed: stopFailed)
                        if stopFailed {
                            Text("收走失败，可再点一次。")
                                .font(.footnote)
                                .foregroundColor(.secondary)
                                .multilineTextAlignment(.center)
                                .padding(.horizontal, 24)
                        }
                    } else {
                        Text("麦麦会在整个屏幕上随机散步、坐下、打盹、追蝴蝶……点它会随机撒娇互动。把 App 留在后台麦麦才会继续玩，不要上滑杀掉。")
                            .font(.footnote)
                            .foregroundColor(.secondary)
                            .multilineTextAlignment(.center)
                            .padding(.horizontal, 24)
                        Text("不会自动收起，需要手动点上面的按钮。")
                            .font(.footnote)
                            .foregroundColor(.secondary)
                            .multilineTextAlignment(.center)
                            .padding(.horizontal, 24)
                    }
                }
            } else if phase == .idle {
                Button(action: run) {
                    Text("放柴犬出去")
                        .foregroundColor(.blue)
                }
                .buttonStyle(.plain)
                .disabled(!isEnabled)
            } else {
                if phase == .failed {
                    Text("failed — reboot and try again")
                        .font(.headline)
                    Button(action: run) {
                        Text("再试一次")
                            .foregroundColor(.blue)
                    }
                    .buttonStyle(.plain)
                    .disabled(!isEnabled)
                }
                stepList(steps: Self.steps, current: runCurrentStep,
                         failed: phase == .failed)
            }
            Spacer()
        }
        .navigationTitle("Demo")
        .navigationBarTitleDisplayMode(.inline)
        .onAppear {
            if CommandLine.arguments.contains("--auto-run") {
                // Give the first frame a moment to render before starting.
                DispatchQueue.main.asyncAfter(deadline: .now() + 0.5) {
                    run()
                }
            }
        }
        .onReceive(NotificationCenter.default.publisher(
            for: UIApplication.willTerminateNotification)) { _ in
            RemoteCallPetTerminateCleanup()
        }
    }

    private func run() {
        guard isEnabled else { return }
        phase = .kaslr
        lastStep = 1
        stopFailed = false
        stopped = false
        // Long exploit phases: keep the display from sleeping mid-run.
        UIApplication.shared.isIdleTimerDisabled = true
        RemoteCallRun { newPhase in
            DispatchQueue.main.async {
                if let mapped = Phase(rawValue: Int(newPhase.rawValue)) {
                    if mapped.rawValue >= 1 && mapped.rawValue <= 9 {
                        lastStep = mapped.rawValue
                    }
                    phase = mapped
                    if mapped == .failed || mapped == .done {
                        UIApplication.shared.isIdleTimerDisabled = false
                    }
                    if mapped == .done {
                        PetAudioKeepalive.shared.start()
                    } else if mapped == .failed {
                        PetAudioKeepalive.shared.stop()
                    }
                }
            }
        }
    }

    private func stop() {
        guard phase == .done, !stopping, !stopped else { return }
        stopping = true
        stopFailed = false
        stopStep = 1
        RemoteCallStop({ step in
            DispatchQueue.main.async {
                let value = Int(step)
                if value >= 1 && value <= Self.stopSteps.count {
                    stopStep = value
                }
            }
        }, { ok in
            DispatchQueue.main.async {
                stopping = false
                if ok {
                    stopped = true
                    stopStep = 0
                    PetAudioKeepalive.shared.stop()
                } else {
                    stopFailed = true
                }
            }
        })
    }
}


/// Silent looping audio keeps the app running in the background while the
/// walking pet's RemoteCall loop is active.  The pet itself lives in
/// SpringBoard's window, but the per-step window moves are driven from the
/// app process, so the app must not get suspended before the user taps
/// 收走柴犬.
final class PetAudioKeepalive: NSObject {
    static let shared = PetAudioKeepalive()
    private var player: AVAudioPlayer?

    private override init() {
        super.init()
        NotificationCenter.default.addObserver(
            self, selector: #selector(handleInterruption(_:)),
            name: AVAudioSession.interruptionNotification, object: nil)
        NotificationCenter.default.addObserver(
            self, selector: #selector(handleMediaReset),
            name: AVAudioSession.mediaServicesWereResetNotification,
            object: nil)
    }

    @objc private func handleInterruption(_ note: Notification) {
        guard let info = note.userInfo,
              let raw = info[AVAudioSessionInterruptionTypeKey] as? UInt,
              let type = AVAudioSession.InterruptionType(rawValue: raw),
              type == .ended else { return }
        if player != nil {
            try? AVAudioSession.sharedInstance().setActive(true)
            player?.play()
        }
    }

    @objc private func handleMediaReset() {
        let wasRunning = player != nil
        player = nil
        if wasRunning { start() }
    }

    func start() {
        if player != nil { return }
        let session = AVAudioSession.sharedInstance()
        do {
            try session.setCategory(.playback, mode: .default,
                                    options: [.mixWithOthers])
            try session.setActive(true)
        } catch {
            // Without an active session the pet still walks while the app is
            // foreground; only background continuation is lost.
        }
        let sampleRate = 8000
        let sampleCount = sampleRate
        let dataSize = sampleCount * 2
        var wav = Data(capacity: 44 + dataSize)
        func appendLE32(_ value: UInt32) {
            var v = value.littleEndian
            withUnsafeBytes(of: &v) { wav.append(contentsOf: $0) }
        }
        func appendLE16(_ value: UInt16) {
            var v = value.littleEndian
            withUnsafeBytes(of: &v) { wav.append(contentsOf: $0) }
        }
        wav.append(contentsOf: Array("RIFF".utf8))
        appendLE32(UInt32(36 + dataSize))
        wav.append(contentsOf: Array("WAVEfmt ".utf8))
        appendLE32(16)
        appendLE16(1)                         // PCM
        appendLE16(1)                         // mono
        appendLE32(UInt32(sampleRate))
        appendLE32(UInt32(sampleRate * 2))    // byte rate
        appendLE16(2)                         // block align
        appendLE16(16)                        // bits per sample
        wav.append(contentsOf: Array("data".utf8))
        appendLE32(UInt32(dataSize))
        let samples = [Int16](repeating: 1, count: sampleCount)
        samples.withUnsafeBufferPointer { buffer in
            guard let base = buffer.baseAddress else { return }
            wav.append(UnsafeBufferPointer(
                start: UnsafeRawPointer(base).assumingMemoryBound(to: UInt8.self),
                count: dataSize))
        }
        do {
            let audioPlayer = try AVAudioPlayer(data: wav)
            audioPlayer.numberOfLoops = -1
            audioPlayer.volume = 0.01
            audioPlayer.prepareToPlay()
            if audioPlayer.play() {
                player = audioPlayer
            }
        } catch {
            player = nil
        }
    }

    func stop() {
        player?.stop()
        player = nil
        try? AVAudioSession.sharedInstance().setActive(
            false, options: [.notifyOthersOnDeactivation])
    }
}
