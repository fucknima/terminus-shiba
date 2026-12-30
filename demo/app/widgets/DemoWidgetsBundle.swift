import ActivityKit
import Foundation
import SwiftUI
import WidgetKit

@main
struct DemoWidgetsBundle: WidgetBundle {
    var body: some Widget {
        KernelDownloadLiveActivity()
    }
}

struct KernelDownloadLiveActivity: Widget {
    var body: some WidgetConfiguration {
        ActivityConfiguration(for: KernelDownloadAttributes.self) { context in
            VStack(alignment: .leading, spacing: 6) {
                HStack(spacing: 6) {
                    Image(systemName: "internaldrive")
                        .foregroundStyle(.orange)
                    Text(context.attributes.title)
                        .font(.headline)
                    Spacer(minLength: 0)
                    Text(Self.percentText(context.state.progress))
                        .font(.headline)
                        .monospacedDigit()
                }
                ProgressView(value: Self.clamped(context.state.progress))
                    .tint(.orange)
                Text(Self.detailLine(context.state))
                    .font(.caption)
                    .foregroundStyle(.secondary)
                    .lineLimit(1)
            }
            .padding(16)
        } dynamicIsland: { context in
            DynamicIsland {
                DynamicIslandExpandedRegion(.leading) {
                    Image(systemName: "internaldrive")
                        .foregroundStyle(.orange)
                }
                DynamicIslandExpandedRegion(.trailing) {
                    Text(Self.percentText(context.state.progress))
                        .monospacedDigit()
                }
                DynamicIslandExpandedRegion(.center) {
                    Text(context.attributes.title)
                        .font(.headline)
                        .lineLimit(1)
                }
                DynamicIslandExpandedRegion(.bottom) {
                    VStack(spacing: 4) {
                        ProgressView(value: Self.clamped(context.state.progress))
                            .tint(.orange)
                        Text(Self.detailLine(context.state))
                            .font(.caption2)
                            .foregroundStyle(.secondary)
                            .lineLimit(1)
                    }
                }
            } compactLeading: {
                Image(systemName: "internaldrive")
                    .foregroundStyle(.orange)
            } compactTrailing: {
                Text(Self.percentText(context.state.progress))
                    .monospacedDigit()
            } minimal: {
                Gauge(value: Self.clamped(context.state.progress), in: 0...1) {
                    Image(systemName: "internaldrive")
                }
                .tint(.orange)
            }
        }
    }

    static func clamped(_ value: Double) -> Double {
        min(max(value, 0), 1)
    }

    static func percentText(_ value: Double) -> String {
        String(format: "%.0f%%", clamped(value) * 100)
    }

    static func detailLine(_ state: KernelDownloadAttributes.ContentState) -> String {
        if !state.detail.isEmpty { return state.detail }
        if state.total > 0 {
            let mb = Double(state.downloaded) / 1048576.0
            let total = Double(state.total) / 1048576.0
            let speed = state.speedBytesPerSecond / 1048576.0
            return String(format: "%.1f / %.1f MB · %.2f MB/s", mb, total, speed)
        }
        return state.status
    }
}
