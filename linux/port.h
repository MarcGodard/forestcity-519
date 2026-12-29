// Linux stand-in for Apple frameworks gridlock.cpp uses. Only calls game makes. Impl: paint.cpp, sound.cpp, screen.cpp.
// X11 headers stay out of here: X11 `Window`, `Font` clash with game types.
#pragma once
#define PORTED
#ifdef _WIN32
#include "../windows/gl.h"
#else
#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#endif
#include <cstddef>
#include <cstdint>
#include <string>
#ifndef GL_TEXTURE_MAX_ANISOTROPY_EXT
#define GL_TEXTURE_MAX_ANISOTROPY_EXT 0x84FE
#endif

// ---- CoreFoundation ----
struct CFObj {
  int refs = 1;
  virtual ~CFObj() {}
};
typedef CFObj *CFTypeRef;
struct CFStr;
struct CTFont;
struct CTLine;
struct CFAttr;
typedef CFStr *CFStringRef;
typedef CTFont *CTFontRef;
typedef CTLine *CTLineRef;
typedef CFAttr *CFAttributedStringRef;
typedef CFAttr *CFDictionaryRef;
typedef int32_t OSStatus;
typedef uint32_t UInt32;
typedef uint16_t UniChar, CGGlyph;
enum { noErr = 0, kCFStringEncodingUTF8 = 0 };
extern const char *const kCTFontAttributeName, *const kCTForegroundColorFromContextAttributeName, *const kCFBooleanTrue;
extern const int kCFTypeDictionaryKeyCallBacks, kCFTypeDictionaryValueCallBacks;
void CFRelease(CFTypeRef o);
void CFRelease(CFStringRef o);
void CFRelease(CTFontRef o);
void CFRelease(CTLineRef o);
void CFRelease(CFAttributedStringRef o);
CFStringRef CFStringCreateWithCString(void *, const char *s, int);
CFDictionaryRef CFDictionaryCreate(void *, const void **k, const void **v, int n, const int *, const int *);  // v[0] must be font
CFAttributedStringRef CFAttributedStringCreate(void *, CFStringRef s, CFDictionaryRef d);

// ---- CoreGraphics ----
struct CGPoint {
  double x, y;
};
struct CGSize {
  double width, height;
};
struct CGRect {
  CGPoint origin;
  CGSize size;
};
inline CGRect CGRectMake(double x, double y, double w, double h) { return {{x, y}, {w, h}}; }
struct CGCtx;
typedef CGCtx *CGContextRef;
typedef int CGColorSpaceRef;  // 1 gray, 3 RGB
enum { kCGImageAlphaNone = 0, kCGImageAlphaPremultipliedLast = 1 };
enum { kCGLineCapRound = 1, kCGLineJoinRound = 1, kCGTextFill = 0, kCGTextFillStroke = 2, kCGBlendModeClear = 16 };
static const int CGAffineTransformIdentity = 0;
inline CGColorSpaceRef CGColorSpaceCreateDeviceRGB() { return 3; }
inline CGColorSpaceRef CGColorSpaceCreateDeviceGray() { return 1; }
inline void CGColorSpaceRelease(CGColorSpaceRef) {}
CGContextRef CGBitmapContextCreate(void *px, size_t w, size_t h, size_t bits, size_t stride, CGColorSpaceRef cs, int alpha);
void CGContextRelease(CGContextRef);  // gray pixels reach px only here
void CGContextSaveGState(CGContextRef);
void CGContextRestoreGState(CGContextRef);
void CGContextTranslateCTM(CGContextRef, double x, double y);
void CGContextScaleCTM(CGContextRef, double x, double y);
void CGContextRotateCTM(CGContextRef, double a);
void CGContextSetRGBFillColor(CGContextRef, double r, double g, double b, double a);
void CGContextSetRGBStrokeColor(CGContextRef, double r, double g, double b, double a);
void CGContextSetGrayFillColor(CGContextRef, double v, double a);
void CGContextSetLineWidth(CGContextRef, double w);
void CGContextSetLineCap(CGContextRef, int);
void CGContextSetLineJoin(CGContextRef, int);
void CGContextSetBlendMode(CGContextRef, int);
void CGContextFillRect(CGContextRef, CGRect);
void CGContextClearRect(CGContextRef, CGRect);
void CGContextStrokeRect(CGContextRef, CGRect);
void CGContextFillEllipseInRect(CGContextRef, CGRect);
void CGContextStrokeEllipseInRect(CGContextRef, CGRect);
void CGContextClipToRect(CGContextRef, CGRect);
void CGContextMoveToPoint(CGContextRef, double x, double y);
void CGContextAddLineToPoint(CGContextRef, double x, double y);
void CGContextAddQuadCurveToPoint(CGContextRef, double cx, double cy, double x, double y);
void CGContextClosePath(CGContextRef);
void CGContextFillPath(CGContextRef);
void CGContextStrokePath(CGContextRef);
void CGContextSetTextMatrix(CGContextRef, int);
void CGContextSetTextDrawingMode(CGContextRef, int);
void CGContextSetTextPosition(CGContextRef, double x, double y);

// ---- CoreText ----
enum { kCTFontOrientationHorizontal = 1 };
CTFontRef CTFontCreateWithName(CFStringRef name, double size, const void *);
double CTFontGetCapHeight(CTFontRef);
bool CTFontGetGlyphsForCharacters(CTFontRef, const UniChar *u, CGGlyph *g, long n);
CGRect CTFontGetBoundingRectsForGlyphs(CTFontRef, int, const CGGlyph *g, CGRect *r, long n);
double CTFontGetAdvancesForGlyphs(CTFontRef, int, const CGGlyph *g, CGSize *a, long n);
void CTFontDrawGlyphs(CTFontRef, const CGGlyph *g, const CGPoint *p, size_t n, CGContextRef);
CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef);
double CTLineGetTypographicBounds(CTLineRef, double *, double *, double *);
void CTLineDraw(CTLineRef, CGContextRef);

// ---- sound: calls back from own thread for n stereo frames ----
struct PlatSound;
PlatSound *platSoundOpen(int rate, void (*fill)(void *self, float *l, float *r, int n), void *self);  // null: no device
void platSoundClose(PlatSound *);

// ---- window ----
enum PlatEv { PE_KEY, PE_BUTTON, PE_MOVE, PE_LOOK, PE_WHEEL, PE_CLOSE, PE_AWAY, PE_PLACE, PE_FULL, PE_PASTE };
struct PlatEvent {
  PlatEv type;
  int code;      // KEY: macOS key code (game's own numbering), 128 shift, 129 ctrl. BUTTON: 1 left, 3 right
  bool down;
  float x, y;    // BUTTON, MOVE: pixels from top left. LOOK: travel. WHEEL: y
  char text[8];  // KEY down: what it types, UTF-8, "\x16" for Ctrl+V. code is -1 for a key the game has no number for
};
bool platOpen(const char *title);
bool platHidden(int w, int h, bool last = false);  // draws into memory instead of a window. last: behind every other program at the graphics card, where the driver can
void platClose();
bool platNext(PlatEvent &e);
bool platActive();
bool platVisible();
void platSize(int &w, int &h);
double platHz();
void platGrab(bool on);
void platFull();
bool platWhole();  // the window fills the screen
void platSwap();
void platPointer(float &x, float &y);
void platType(bool on);       // a text field is open: dead keys and Compose put letters together, which would swallow keys of the game
void platPaste();            // asks for the clipboard; PE_PASTE when it has come
extern std::string platPasted;
char platLabel(int letter);  // 0..25 by US position, what keyboard prints there, 0: unknown
double platNow();
// For src/headset.h and src/screens.h
void platBeat(bool on);                // whether handing over a picture waits for the screen
void platCurrent();                    // the game's own context again, if somebody took it away
void platGraphics(void *o[5]);         // Linux: display, visual, FB config, drawable, context. Windows: device and rendering context
const char *platGraphicsExtension();   // what OpenXR needs besides for a context without a window, or null
void platSpan(bool on);                // the whole screen means all of them
