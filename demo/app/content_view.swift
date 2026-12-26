import SwiftUI
import UIKit

struct ContentView: View {
    private enum Phase: Int {
        case idle = 0
        case kaslr = 1
        case exploit = 2
        case find = 3
        case remote = 4        // remotecall'ing... (1/3)
        case done = 5
        case failed = 6
        case remote2 = 7       // remotecall'ing... (2/3)
        case remote3 = 8       // remotecall'ing... (3/3)
    }

    @State private var phase: Phase = .idle
    @State private var stopping = false
    @State private var stopped = false
    @State private var stopFailed = false

    private var title: String {
        switch phase {
        case .idle: return "放柴犬出去"
        case .failed: return "failed — reboot and try again"
        case .kaslr: return "defeating kASLR..."
        case .exploit: return "running exploit..."
        case .find: return "finding SpringBoard..."
        case .remote: return "remotecalling... (1/3)"
        case .remote2: return "remotecalling... (2/3)"
        case .remote3: return "remotecalling... (3/3)"
        case .done: return "done!"
        }
    }

    private var isEnabled: Bool {
        phase == .idle || phase == .failed
    }

    private var isBlue: Bool {
        phase == .idle || phase == .done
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
                        Text(stopping ? "正在收走柴犬..." : "收走柴犬")
                    }
                    .disabled(stopping)
                    Text(stopFailed ? "收走失败，可再点一次。" : "不会自动收起，需要手动点上面的按钮。")
                        .font(.footnote)
                        .foregroundColor(.secondary)
                        .multilineTextAlignment(.center)
                        .padding(.horizontal, 24)
                }
            } else {
                Button(action: run) {
                    Text(title)
                        .foregroundColor(isBlue ? .blue : .primary)
                }
                .buttonStyle(.plain)
                .disabled(!isEnabled)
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
        stopFailed = false
        stopped = false
        // Long exploit phases: keep the display from sleeping mid-run.
        UIApplication.shared.isIdleTimerDisabled = true
        RemoteCallRun { newPhase in
            DispatchQueue.main.async {
                if let mapped = Phase(rawValue: Int(newPhase.rawValue)) {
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
