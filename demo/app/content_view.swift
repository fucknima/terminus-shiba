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
        Step(number: 6, title: "搭建麦麦窗口"),
        Step(number: 7, title: "载入图集影片与身体动画"),
        Step(number: 8, title: "植入点击互动"),
        Step(number: 9, title: "恢复现场并完成"),
    ]

    private static let stopSteps: [Step] = [
        Step(number: 1, title: "查找 SpringBoard 进程"),
        Step(number: 2, title: "接管 SpringBoard 线程"),
        Step(number: 3, title: "远程调用测试"),
        Step(number: 4, title: "收起麦麦并移除互动"),
        Step(number: 5, title: "恢复现场并完成"),
    ]

    private static let features: [Feature] = [
        Feature(icon: "figure.walk",
                text: "小跑、坐下、挠痒、打哈欠、打盹、追蝴蝶"),
        Feature(icon: "sparkles",
                text: "图标大小，60 秒一轮巡遍左右半屏"),
        Feature(icon: "hand.tap.fill",
                text: "轻点屏幕：单指爱心 / 双指音符 / 三指星光"),
        Feature(icon: "iphone.slash",
                text: "住进 SpringBoard，关掉 App 也不停"),
    ]

    private static let accent = Color(red: 0.94, green: 0.52, blue: 0.16)

    private static let appVersion: String =
        Bundle.main.object(forInfoDictionaryKey: "CFBundleShortVersionString")
            as? String ?? "5.4"
    private static let buildNumber: String =
        Bundle.main.object(forInfoDictionaryKey: "CFBundleVersion")
            as? String ?? "54"

    @AppStorage("mugi.pet.running") private var petRunning = false
    @AppStorage("mugi.pet.boot") private var petBoot: Double = 0
    @AppStorage("mugi.pet.sbpid") private var petSBPID: Int = 0
    @Environment(\.scenePhase) private var scenePhase
    @State private var phase: Phase = .idle
    @State private var lastStep: Int = 0
    @State private var stopStep: Int = 0
    @State private var stopping = false
    @State private var stopFailed = false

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
        case .window: return "正在搭建麦麦窗口…"
        case .image: return "正在准备图集与动作素材…"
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
        if stopping { return "正在收走麦麦…" }
        if isRunningSteps { return "正在把麦麦送出去…" }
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
                    Text("麦麦 · Mugi")
                        .font(.title2.weight(.bold))
                    Text("v\(Self.appVersion)")
                        .font(.caption.weight(.semibold))
                        .foregroundColor(Self.accent)
                        .padding(.horizontal, 8)
                        .padding(.vertical, 3)
                        .background(Self.accent.opacity(0.14))
                        .clipShape(Capsule())
                }
                HStack(spacing: 6) {
                    Circle().fill(statusColor).frame(width: 8, height: 8)
                    Text(statusText)
                        .font(.subheadline.weight(.medium))
                        .foregroundColor(.secondary)
                }
            }
            Spacer(minLength: 0)
        }
        .padding(16)
        .background(
            LinearGradient(
                colors: [MugiBadge.creamTop, MugiBadge.creamBottom],
                startPoint: .topLeading, endPoint: .bottomTrailing)
        )
        .clipShape(RoundedRectangle(cornerRadius: 26, style: .continuous))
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
        Text("Mugi 桌面柴犬 · v\(Self.appVersion) (\(Self.buildNumber))")
            .font(.caption2)
            .foregroundColor(.secondary)
            .frame(maxWidth: .infinity)
            .padding(.top, 4)
    }

    // MARK: - Sections

    private var launchSection: some View {
        VStack(spacing: 16) {
            card {
                VStack(alignment: .leading, spacing: 8) {
                    Text("把麦麦放到桌面上")
                        .font(.headline)
                    Text("Mugi 同款卡通柴犬，直接住进 SpringBoard，不靠 App 驱动，关掉 App 也会继续玩。")
                        .font(.footnote)
                        .foregroundColor(.secondary)
                        .fixedSize(horizontal: false, vertical: true)
                }
            }
            featureGrid
            primaryButton(title: "放麦麦出去", icon: "pawprint.fill") { run() }
                .disabled(petRunning || isRunningSteps)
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
            primaryButton(title: "收走麦麦", icon: "tray.and.arrow.down.fill") {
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
                footer
            }
            .padding(.horizontal, 16)
            .padding(.vertical, 12)
        }
        .background(Color(uiColor: .systemGroupedBackground))
        .navigationTitle("麦麦")
        .navigationBarTitleDisplayMode(.inline)
        .onAppear {
            refreshPetState()
            if CommandLine.arguments.contains("--auto-run") && !petRunning {
                DispatchQueue.main.asyncAfter(deadline: .now() + 0.5) {
                    run()
                }
            }
        }
        .onChange(of: scenePhase) { _, newPhase in
            if newPhase == .active {
                refreshPetState()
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

    var size: CGFloat = 78

    private static let mugiImage: UIImage? = {
        guard let path = Bundle.main.path(forResource: "mugi_stand",
                                          ofType: "png") else { return nil }
        return UIImage(contentsOfFile: path)
    }()

    var body: some View {
        let corner = size * 0.24
        ZStack {
            RoundedRectangle(cornerRadius: corner, style: .continuous)
                .fill(LinearGradient(
                    colors: [Self.creamTop, Self.creamBottom],
                    startPoint: .top, endPoint: .bottom))
            if let image = Self.mugiImage {
                Image(uiImage: image)
                    .resizable()
                    .interpolation(.high)
                    .scaledToFit()
                    .frame(width: size * 0.82, height: size * 0.82)
            } else {
                Text("🐕").font(.system(size: size * 0.5))
            }
        }
        .frame(width: size, height: size)
        .clipShape(RoundedRectangle(cornerRadius: corner, style: .continuous))
        .overlay(
            RoundedRectangle(cornerRadius: corner, style: .continuous)
                .stroke(Color.orange.opacity(0.25), lineWidth: 1))
    }
}
