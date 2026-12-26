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
        Step(number: 8, title: "启动弹跳动画"),
        Step(number: 9, title: "恢复现场并完成"),
    ]

    private enum StepState: Equatable {
        case pending
        case current
        case completed
        case failed
    }

    @State private var phase: Phase = .idle
    @State private var lastStep: Int = 0
    @State private var stopping = false
    @State private var stopped = false
    @State private var stopFailed = false

    private var isEnabled: Bool {
        phase == .idle || phase == .failed
    }

    private func state(for step: Int) -> StepState {
        if phase == .done { return .completed }
        if phase == .failed {
            if step < lastStep { return .completed }
            if step == lastStep { return .failed }
            return .pending
        }
        let current = phase.rawValue
        if current == 0 { return .pending }
        if step < current { return .completed }
        if step == current { return .current }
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

    private var stepList: some View {
        VStack(alignment: .leading, spacing: 10) {
            ForEach(Self.steps, id: \.number) { step in
                let st = state(for: step.number)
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
                    Text("柴犬在屏幕上弹跳 🐕").font(.headline)
                    Button(action: stop) {
                        HStack(spacing: 8) {
                            if stopping {
                                ProgressView().scaleEffect(0.8)
                            }
                            Text(stopping ? "正在收走柴犬..." : "收走柴犬")
                        }
                    }
                    .disabled(stopping)
                    Text(stopFailed ? "收走失败，可再点一次。" : "不会自动收起，需要手动点上面的按钮。")
                        .font(.footnote)
                        .foregroundColor(.secondary)
                        .multilineTextAlignment(.center)
                        .padding(.horizontal, 24)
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
                stepList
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
                }
            }
        }
    }

    private func stop() {
        guard phase == .done, !stopping, !stopped else { return }
        stopping = true
        stopFailed = false
        RemoteCallStop { ok in
            DispatchQueue.main.async {
                stopping = false
                if ok {
                    stopped = true
                } else {
                    stopFailed = true
                }
            }
        }
    }
}
