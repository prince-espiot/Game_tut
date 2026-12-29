import AppKit
import Foundation

let size = 1024
let root = URL(fileURLWithPath: CommandLine.arguments.count > 1
    ? CommandLine.arguments[1]
    : FileManager.default.currentDirectoryPath)
let outURL = URL(fileURLWithPath: CommandLine.arguments.count > 2
    ? CommandLine.arguments[2]
    : "ios/Assets.xcassets/AppIcon.appiconset/AppIcon.png")

func load(_ relative: String) -> CGImage? {
    let url = root.appendingPathComponent(relative)
    guard let image = NSImage(contentsOf: url) else { return nil }
    var rect = CGRect(origin: .zero, size: image.size)
    return image.cgImage(forProposedRect: &rect, context: nil, hints: nil)
}

let colorSpace = CGColorSpaceCreateDeviceRGB()
guard let ctx = CGContext(
    data: nil,
    width: size,
    height: size,
    bitsPerComponent: 8,
    bytesPerRow: 0,
    space: colorSpace,
    bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue
) else {
    fputs("Could not create graphics context\n", stderr)
    exit(1)
}

ctx.setFillColor(red: 0.03, green: 0.03, blue: 0.08, alpha: 1)
ctx.fill(CGRect(x: 0, y: 0, width: size, height: size))

if let bg = load("Resources/studio/bg_menu.png") {
    ctx.setAlpha(0.95)
    ctx.interpolationQuality = .high
    ctx.draw(bg, in: CGRect(x: 0, y: 0, width: size, height: size))
    ctx.setAlpha(1)
}

let glow = CGGradient(
    colorsSpace: colorSpace,
    colors: [
        NSColor(calibratedRed: 0.18, green: 0.42, blue: 0.85, alpha: 0.55).cgColor,
        NSColor(calibratedRed: 0.03, green: 0.03, blue: 0.08, alpha: 0).cgColor
    ] as CFArray,
    locations: [0, 1]
)!
ctx.drawRadialGradient(
    glow,
    startCenter: CGPoint(x: size / 2, y: size / 2 + 40),
    startRadius: 20,
    endCenter: CGPoint(x: size / 2, y: size / 2 + 40),
    endRadius: 420,
    options: [.drawsAfterEndLocation]
)

if let star = load("Resources/studio/effects/star1.png") {
    ctx.setBlendMode(.plusLighter)
    ctx.setAlpha(0.55)
    let points = [
        CGRect(x: 120, y: 760, width: 90, height: 90),
        CGRect(x: 820, y: 700, width: 70, height: 70),
        CGRect(x: 180, y: 180, width: 56, height: 56),
        CGRect(x: 780, y: 220, width: 48, height: 48)
    ]
    for rect in points {
        ctx.draw(star, in: rect)
    }
    ctx.setBlendMode(.normal)
    ctx.setAlpha(1)
}

if let ship = load("Resources/studio/player.png") {
    let shipW = 640.0
    let shipH = shipW * (Double(ship.height) / Double(ship.width))
    let shipRect = CGRect(
        x: (Double(size) - shipW) / 2,
        y: (Double(size) - shipH) / 2 + 20,
        width: shipW,
        height: shipH
    )
    ctx.interpolationQuality = .none
    ctx.draw(ship, in: shipRect)
}

if let badge = load("Resources/studio/power_score.png") {
    ctx.interpolationQuality = .none
    ctx.draw(badge, in: CGRect(x: 742, y: 118, width: 168, height: 168))
}

guard let cgImage = ctx.makeImage() else {
    fputs("Could not export icon image\n", stderr)
    exit(1)
}

let rep = NSBitmapImageRep(cgImage: cgImage)
rep.size = NSSize(width: size, height: size)
guard let data = rep.representation(using: .png, properties: [:]) else {
    fputs("Could not encode PNG\n", stderr)
    exit(1)
}

try FileManager.default.createDirectory(
    at: outURL.deletingLastPathComponent(),
    withIntermediateDirectories: true
)
try data.write(to: outURL)
print("Wrote \(outURL.path)")
