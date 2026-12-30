import ActivityKit
import Foundation

/// Shared Live Activity attributes (compiled into both the app and the widget
/// extension).  Used for kernelcache download progress and for the 放/收
/// remote-call step progress shown in the Dynamic Island.
struct KernelDownloadAttributes: ActivityAttributes {
    public struct ContentState: Codable, Hashable {
        var progress: Double
        var downloaded: Int64
        var total: Int64
        var speedBytesPerSecond: Double
        var status: String
        var detail: String
        var updatedAt: Date
    }

    /// Shown across the Dynamic Island / lock screen, e.g. "二狗 · 内核缓存".
    var title: String
}
