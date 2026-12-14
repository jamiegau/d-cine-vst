// SPDX-License-Identifier: MIT | https://github.com/jamiegau/d-cine-vst
import Cocoa
let folder = URL(fileURLWithPath:CommandLine.arguments[1])
for n in [16, 32, 128, 256, 512] {
    for scale in [1,2] {
        let size = n * scale
        let rep = NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:size,pixelsHigh:size,
            bitsPerSample:8,samplesPerPixel:4,hasAlpha:true,isPlanar:false,
            colorSpaceName:.deviceRGB,bytesPerRow:0,bitsPerPixel:0)!
        NSGraphicsContext.saveGraphicsState()
        let g = NSGraphicsContext(bitmapImageRep:rep)!
        NSGraphicsContext.current = g
        let k = CGFloat(size)/1024
        g.cgContext.scaleBy(x:k,y:k)
        let tile = NSBezierPath(roundedRect:NSRect(x:90,y:90,width:844,height:844),xRadius:185,yRadius:185)
        let upper = NSColor(srgbRed:0.25,green:0.27,blue:0.32,alpha:1)
        let lower = NSColor(srgbRed:0.09,green:0.10,blue:0.13,alpha:1)
        NSGradient(starting:lower,ending:upper)!.draw(in:tile, angle:90)
        let amber = NSColor(srgbRed:1,green:0.77,blue:0.38,alpha:1)
        let red = NSColor(srgbRed:1,green:0.42,blue:0.26,alpha:1)
        for (i,h) in [255,532,394,188].enumerated() {
            let bar = NSBezierPath(roundedRect:NSRect(x:233+i*145,y:252,width:118,height:h),xRadius:20,yRadius:20)
            NSGradient(starting:red,ending:amber)!.draw(in:bar,angle:90)
        }
        NSGraphicsContext.restoreGraphicsState()
        let name = "icon_\(n)x\(n)" + (scale == 2 ? "@2x.png" : ".png")
        try rep.representation(using:.png,properties:[:])!.write(to:folder.appendingPathComponent(name))
    }
}
