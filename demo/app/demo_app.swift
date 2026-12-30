import SwiftUI
import UIKit

final class DemoAppDelegate: NSObject, UIApplicationDelegate {
    func application(_ application: UIApplication,
                     didFinishLaunchingWithOptions launchOptions:
                        [UIApplication.LaunchOptionsKey: Any]?) -> Bool {
        // Create the kernel-cache store early so its background download
        // session can receive completion events after a relaunch.
        _ = KernelCacheStore.shared
        return true
    }

    func application(_ application: UIApplication,
                     handleEventsForBackgroundURLSession identifier: String,
                     completionHandler: @escaping () -> Void) {
        KernelCacheStore.shared.backgroundCompletionHandler = completionHandler
        KernelCacheStore.shared.adoptBackgroundEvents()
    }
}

@main
struct DemoApp: App {
    @UIApplicationDelegateAdaptor(DemoAppDelegate.self) private var appDelegate

    var body: some Scene {
        WindowGroup {
            NavigationStack {
                ContentView()
            }
        }
    }
}
