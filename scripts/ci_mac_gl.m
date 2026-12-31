/* The Macs of the CI are virtual and have no graphics card that OpenGL can
 * use, and GLFW asks for one. Loaded into the game with
 * DYLD_INSERT_LIBRARIES, this takes the request away and Apple's software
 * renderer draws, so what is tested is the very file that players get.
 *   clang -dynamiclib -framework Cocoa -framework OpenGL ci_mac_gl.m -o gl.dylib */
#define GL_SILENCE_DEPRECATION
#import <Cocoa/Cocoa.h>
#import <objc/runtime.h>

typedef id (*Init)(id, SEL, const NSOpenGLPixelFormatAttribute *);
static Init original;

static bool takes_value(NSOpenGLPixelFormatAttribute a)
{
    switch (a) {
    case NSOpenGLPFAAuxBuffers: case NSOpenGLPFAColorSize: case NSOpenGLPFAAlphaSize: case NSOpenGLPFADepthSize:
    case NSOpenGLPFAStencilSize: case NSOpenGLPFAAccumSize: case NSOpenGLPFASampleBuffers: case NSOpenGLPFASamples:
    case NSOpenGLPFARendererID: case NSOpenGLPFAScreenMask: case NSOpenGLPFAOpenGLProfile:
        return true;
    default:
        return false;
    }
}

static id without_card(id self, SEL name, const NSOpenGLPixelFormatAttribute *attributes)
{
    NSOpenGLPixelFormatAttribute kept[64];
    int n = 0;
    for (int i = 0; attributes[i] != 0 && n < 60; i++) {
        if (attributes[i] == NSOpenGLPFAAccelerated) {
            continue;
        }
        kept[n++] = attributes[i];
        if (takes_value(attributes[i])) {
            kept[n++] = attributes[++i];
        }
    }
    kept[n] = 0;
    return original(self, name, kept);
}

__attribute__((constructor)) static void install(void)
{
    Method m = class_getInstanceMethod([NSOpenGLPixelFormat class], @selector(initWithAttributes:));
    original = (Init)method_setImplementation(m, (IMP)without_card);
}
