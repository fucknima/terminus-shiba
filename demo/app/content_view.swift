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
        Step(number: 6, title: "搭建麦麦窗口"),
        Step(number: 7, title: "绘制纯代码柴犬"),
        Step(number: 8, title: "植入自主动作与互动"),
        Step(number: 9, title: "恢复现场并完成"),
    ]

    private static let stopSteps: [Step] = [
        Step(number: 1, title: "查找 SpringBoard 进程"),
        Step(number: 2, title: "接管 SpringBoard 线程"),
        Step(number: 3, title: "远程调用测试"),
        Step(number: 4, title: "收起麦麦并移除互动"),
        Step(number: 5, title: "恢复现场并完成"),
    ]

    private enum StepState: Equatable {
        case pending
        case current
        case completed
        case failed
    }

    @AppStorage("mugi.pet.running") private var petRunning = false
    @AppStorage("mugi.pet.boot") private var petBoot: Double = 0
    @AppStorage("mugi.pet.sbpid") private var petSBPID: Int = 0
    @Environment(\.scenePhase) private var scenePhase
    @State private var phase: Phase = .idle
    @State private var lastStep: Int = 0
    @State private var stopStep: Int = 0
    @State private var stopping = false
    @State private var stopFailed = false

    private var isRunningSteps: Bool {
        phase.rawValue >= 1 && phase.rawValue <= 9
    }

    private var runCurrentStep: Int {
        if phase == .failed { return lastStep }
        if isRunningSteps { return phase.rawValue }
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
        case .pending: return Color.secondary.opacity(0.5)
        }
    }

    private func stepList(steps: [Step], current: Int,
                          failed: Bool) -> some View {
        VStack(alignment: .leading, spacing: 11) {
            ForEach(steps, id: \.number) { step in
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
        .padding(18)
        .frame(maxWidth: .infinity, alignment: .leading)
        .background(Color(uiColor: .secondarySystemBackground))
        .clipShape(RoundedRectangle(cornerRadius: 22, style: .continuous))
    }

    private var petPreview: some View {
        CodeShibaBadge()
    }

    private struct Feature: Identifiable {
        let icon: String
        let text: String
        var id: String { text }
    }

    private var features: [Feature] {
        [
            Feature(icon: "figure.walk",
                    text: "自己满屏幕随机散步，走到哪算哪"),
            Feature(icon: "sparkles",
                    text: "摇尾巴、抖耳朵、眨眼、歪头，自主动个不停"),
            Feature(icon: "hand.tap.fill",
                    text: "轻点屏幕：单指 / 双指 / 三指触发不同互动"),
            Feature(icon: "iphone.slash",
                    text: "纯代码绘制，住进 SpringBoard，关掉 App 也不停"),
        ]
    }

    private var activeCard: some View {
        VStack(spacing: 16) {
            HStack(spacing: 14) {
                petPreview
                VStack(alignment: .leading, spacing: 8) {
                    Text("麦麦 · Mugi")
                        .font(.title2.weight(.bold))
                    HStack(spacing: 6) {
                        Circle().fill(Color.green).frame(width: 8, height: 8)
                        Text("正在桌面上自由活动")
                            .font(.subheadline.weight(.medium))
                            .foregroundColor(.secondary)
                    }
                    Text("\(Image(systemName: "iphone")) 关掉 App 也会继续玩")
                        .font(.footnote)
                        .foregroundColor(.secondary)
                }
                Spacer(minLength: 0)
            }
            .padding(18)
            .background(Color(uiColor: .secondarySystemBackground))
            .clipShape(RoundedRectangle(cornerRadius: 26, style: .continuous))

            if stopping || stopFailed {
                stepList(steps: Self.stopSteps, current: max(stopStep, 1),
                         failed: stopFailed)
                if stopFailed {
                    Text("收走失败，可再点一次。")
                        .font(.footnote)
                        .foregroundColor(.secondary)
                    Button(action: stop) {
                        Text("再试一次收走")
                            .font(.headline)
                            .frame(maxWidth: .infinity)
                            .padding(.vertical, 14)
                    }
                    .buttonStyle(.borderedProminent)
                    .tint(.orange)
                }
            } else {
                VStack(spacing: 12) {
                    ForEach(features) { feature in
                        HStack(alignment: .top, spacing: 12) {
                            Image(systemName: feature.icon)
                                .font(.system(size: 15, weight: .semibold))
                                .foregroundColor(.orange)
                                .frame(width: 24)
                            Text(feature.text)
                                .font(.subheadline)
                                .foregroundColor(.primary)
                            Spacer(minLength: 0)
                        }
                    }
                }
                .padding(18)
                .frame(maxWidth: .infinity, alignment: .leading)
                .background(Color(uiColor: .secondarySystemBackground))
                .clipShape(RoundedRectangle(cornerRadius: 22,
                                            style: .continuous))

                Button(action: stop) {
                    HStack(spacing: 8) {
                        if stopping {
                            ProgressView().scaleEffect(0.8)
                        }
                        Text(stopping ? "正在收走麦麦…" : "收走麦麦")
                            .font(.headline)
                    }
                    .frame(maxWidth: .infinity)
                    .padding(.vertical, 15)
                }
                .buttonStyle(.borderedProminent)
                .tint(.orange)
                .disabled(stopping)
            }
        }
    }

    private var launchCard: some View {
        VStack(spacing: 18) {
            HStack(spacing: 14) {
                petPreview
                VStack(alignment: .leading, spacing: 8) {
                    Text("麦麦 · Mugi")
                        .font(.title2.weight(.bold))
                    Text("纯代码柴犬 · 自主行动版")
                        .font(.subheadline)
                        .foregroundColor(.secondary)
                    Text("纯代码画出来的卡通柴犬，直接住进 SpringBoard，不靠 App 驱动，也不用任何图片素材。")
                        .font(.footnote)
                        .foregroundColor(.secondary)
                        .fixedSize(horizontal: false, vertical: true)
                }
                Spacer(minLength: 0)
            }
            .padding(18)
            .background(Color(uiColor: .secondarySystemBackground))
            .clipShape(RoundedRectangle(cornerRadius: 26,
                                        style: .continuous))

            VStack(spacing: 12) {
                ForEach(features) { feature in
                    HStack(alignment: .top, spacing: 12) {
                        Image(systemName: feature.icon)
                            .font(.system(size: 15, weight: .semibold))
                            .foregroundColor(.orange)
                            .frame(width: 24)
                        Text(feature.text)
                            .font(.subheadline)
                        Spacer(minLength: 0)
                    }
                }
            }
            .padding(18)
            .frame(maxWidth: .infinity, alignment: .leading)
            .background(Color(uiColor: .secondarySystemBackground))
            .clipShape(RoundedRectangle(cornerRadius: 22,
                                        style: .continuous))

            Button(action: run) {
                Text("放麦麦出去")
                    .font(.headline)
                    .frame(maxWidth: .infinity)
                    .padding(.vertical, 15)
            }
            .buttonStyle(.borderedProminent)
            .tint(.orange)
            .disabled(petRunning || isRunningSteps)
        }
    }

    var body: some View {
        ScrollView {
            VStack(spacing: 16) {
                if petRunning {
                    activeCard
                } else if isRunningSteps {
                    VStack(spacing: 14) {
                        HStack(spacing: 10) {
                            ProgressView()
                            Text(runTitle)
                                .font(.headline)
                        }
                        .frame(maxWidth: .infinity, alignment: .leading)
                        stepList(steps: Self.steps, current: runCurrentStep,
                                 failed: false)
                    }
                } else if phase == .failed {
                    VStack(spacing: 14) {
                        Text("失败 — 建议重启后再试")
                            .font(.headline)
                            .foregroundColor(.red)
                        stepList(steps: Self.steps, current: lastStep,
                                 failed: true)
                        Button(action: run) {
                            Text("再试一次")
                                .font(.headline)
                                .frame(maxWidth: .infinity)
                                .padding(.vertical, 14)
                        }
                        .buttonStyle(.borderedProminent)
                        .tint(.orange)
                    }
                } else {
                    launchCard
                }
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

    private var runTitle: String {
        switch phase {
        case .kaslr: return "正在解析内核滑动…"
        case .krw: return "正在初始化内核读写…"
        case .find: return "正在查找 SpringBoard…"
        case .takeOver: return "正在接管 SpringBoard 线程…"
        case .remoteTest: return "正在远程调用测试…"
        case .window: return "正在搭建麦麦窗口…"
        case .image: return "正在准备动作素材…"
        case .animation: return "正在写入自主行为…"
        case .restore: return "正在恢复现场…"
        default: return "准备中…"
        }
    }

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

private struct CodeShibaBadge: View {
    var body: some View {
        ZStack {
            RoundedRectangle(cornerRadius: 30, style: .continuous)
                .fill(LinearGradient(
                    colors: [Color(red: 1.0, green: 0.96, blue: 0.88),
                             Color(red: 1.0, green: 0.88, blue: 0.72)],
                    startPoint: .top, endPoint: .bottom))
            ZStack {
                Capsule().fill(Color.orange)
                    .frame(width: 26, height: 30)
                    .rotationEffect(.degrees(28)).offset(x: 40, y: 18)
                Circle().fill(Color.white.opacity(0.92))
                    .frame(width: 16, height: 16).offset(x: 49, y: 6)
                Capsule().fill(Color.orange)
                    .frame(width: 18, height: 26).offset(x: -22, y: 42)
                Capsule().fill(Color.orange)
                    .frame(width: 18, height: 26).offset(x: 22, y: 42)
                Capsule().fill(Color.white.opacity(0.92))
                    .frame(width: 22, height: 10).offset(x: -22, y: 56)
                Capsule().fill(Color.white.opacity(0.92))
                    .frame(width: 22, height: 10).offset(x: 22, y: 56)
                Ellipse().fill(Color.orange)
                    .frame(width: 70, height: 60).offset(y: 26)
                Ellipse().fill(Color.white.opacity(0.92))
                    .frame(width: 42, height: 40).offset(y: 34)
                Capsule().fill(Color.orange)
                    .frame(width: 24, height: 36)
                    .rotationEffect(.degrees(-18)).offset(x: -23, y: -28)
                Capsule().fill(Color.white.opacity(0.85))
                    .frame(width: 13, height: 22)
                    .rotationEffect(.degrees(-18)).offset(x: -23, y: -27)
                Capsule().fill(Color.orange)
                    .frame(width: 24, height: 36)
                    .rotationEffect(.degrees(18)).offset(x: 23, y: -28)
                Capsule().fill(Color.white.opacity(0.85))
                    .frame(width: 13, height: 22)
                    .rotationEffect(.degrees(18)).offset(x: 23, y: -27)
                Ellipse().fill(Color.orange)
                    .frame(width: 88, height: 64).offset(y: -8)
                Ellipse().fill(Color.white.opacity(0.93))
                    .frame(width: 42, height: 32).offset(x: -24, y: 6)
                Ellipse().fill(Color.white.opacity(0.93))
                    .frame(width: 42, height: 32).offset(x: 24, y: 6)
                Ellipse().fill(Color.white.opacity(0.93))
                    .frame(width: 32, height: 25).offset(y: 10)
                Capsule().fill(Color.black)
                    .frame(width: 9, height: 14).offset(x: -17, y: -8)
                Capsule().fill(Color.black)
                    .frame(width: 9, height: 14).offset(x: 17, y: -8)
                Circle().fill(Color.white)
                    .frame(width: 3, height: 3).offset(x: -19, y: -11)
                Circle().fill(Color.white)
                    .frame(width: 3, height: 3).offset(x: 15, y: -11)
                Capsule().fill(Color.black)
                    .frame(width: 13, height: 9).offset(y: 2)
                Capsule().fill(Color.black)
                    .frame(width: 10, height: 3).offset(y: 12)
                Ellipse().fill(Color.red.opacity(0.22))
                    .frame(width: 15, height: 8).offset(x: -31, y: 9)
                Ellipse().fill(Color.red.opacity(0.22))
                    .frame(width: 15, height: 8).offset(x: 31, y: 9)
            }
            .frame(width: 140, height: 140)
            .scaleEffect(0.84)
        }
        .frame(width: 132, height: 132)
        .overlay(
            RoundedRectangle(cornerRadius: 30, style: .continuous)
                .stroke(Color.orange.opacity(0.25), lineWidth: 1))
    }
}
