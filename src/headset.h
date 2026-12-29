// ============================================================================
//  A HEADSET
//     OpenXR, as far as it needs: finds the program of the headset, waits for
//     its beat, says where the head is, and hands over two pictures and a sheet
//     of writing. The loader (Khronos, Apache 2.0) lies beside the game and is
//     opened only once somebody turns VR on. A Mac has none of this.
//     Directions here are the game's: x ahead, y up, z to the right.
// ============================================================================
#ifdef PORTED
#include "openxr_api.inc"
struct Headset {
  struct Eye {
    vec3 p;
    quat q;
    float l = -1, r = 1, d = -1, u = 1;  // tangents
  } eye[2];
  int w = 0, h = 0;                          // of the picture for one eye
  int fullW = 0, fullH = 0;                  // as large as the runtime would like it. What is drawn may be a corner of that
  bool linear = false;                       // the pictures are kept as sRGB
  static const int SW = 1920, SH = 1080;     // of the sheet
  float period = 1 / 90.f;                   // seconds between two pictures
  bool moved = false;                        // its own idea of the middle has changed
  std::string why, name;                     // why there is none; what it is called
  GLuint mask[2] = {};
  int maskN[2] = {};
  bool fake = false;  // for pictures without a headset, see linux/vr.inc: eyes stand where the script says

  bool open() const { return session || fake; }
  void rest() {  // VR is off: the next time it is turned on everything is tried afresh
    if (instance) close();
    again = 0, why.clear();
  }
  bool running() const { return begun || fake; }

  // ---- the program of the headset ----
#define XR_CALLS(X) \
  X(DestroyInstance) X(GetInstanceProperties) X(GetSystem) X(GetSystemProperties) X(EnumerateViewConfigurationViews) X(EnumerateEnvironmentBlendModes) X(CreateSession) X(DestroySession) X(BeginSession) \
  X(EndSession) X(RequestExitSession) X(PollEvent) X(CreateReferenceSpace) X(DestroySpace) X(EnumerateSwapchainFormats) X(CreateSwapchain) X(DestroySwapchain) X(EnumerateSwapchainImages) \
  X(AcquireSwapchainImage) X(WaitSwapchainImage) X(ReleaseSwapchainImage) X(WaitFrame) X(BeginFrame) X(EndFrame) X(LocateViews) X(GetOpenGLGraphicsRequirementsKHR)
#define X(F) PFN_xr##F F = nullptr;
  XR_CALLS(X)
#undef X
  PFN_xrGetVisibilityMaskKHR GetVisibilityMaskKHR = nullptr;
  PFN_xrGetInstanceProcAddr find = nullptr;
  XrInstance instance = nullptr;
  XrSystemId system = 0;
  XrSession session = nullptr;
  XrSpace space = nullptr;
  XrEnvironmentBlendMode blend = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
  XrTime when = 0;
  XrView view[2];
  bool begun = false, framed = false, lost = false, sent = false;  // sent: he left from the menu of the headset, and is not dragged back in
  double again = 0;  // when to look once more for a headset that sleeps
  struct Chain {
    XrSwapchain c = nullptr;
    std::vector<XrSwapchainImageOpenGLKHR> image;
    std::vector<GLuint> fb;
    int at = -1, w = 0, h = 0;
  } chain[3];  // left, right, sheet

  // The runtime may leave another context current, or change what the game never sets again.
  static void settle() {
    platCurrent();
    glDisable(0x8DB9);  // GL_FRAMEBUFFER_SRGB: the game writes finished colours
    glDisable(GL_SCISSOR_TEST), glDisable(GL_CULL_FACE), glDisable(GL_BLEND), glDisable(GL_STENCIL_TEST);
    glColorMask(1, 1, 1, 1), glDepthMask(GL_TRUE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4), glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0), glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glActiveTexture(GL_TEXTURE0);
    while (glGetError()) {}
  }
  bool no(const std::string &s) {
    why = s;
    fprintf(stderr, "VR: %s\n", s.c_str());
    return false;
  }
  static void *library() {
#ifdef _WIN32
    return dlopen("openxr_loader.dll", 0);
#else
    static void *lib = nullptr;
    char b[4096];
    const ssize_t n = readlink("/proc/self/exe", b, sizeof b - 1);
    std::string at = n > 0 ? std::string(b, n) : "";
    at = at.substr(0, at.rfind('/') + 1);
    if (!lib && !at.empty()) lib = dlopen((at + "libopenxr_loader.so.1").c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!lib) lib = dlopen("libopenxr_loader.so.1", RTLD_NOW | RTLD_LOCAL);
    return lib;
#endif
  }
  bool load() {
    if (instance) return true;
    void *lib = library();
    find = lib ? (PFN_xrGetInstanceProcAddr)dlsym(lib, "xrGetInstanceProcAddr") : nullptr;
    if (!find) return no("The file of the OpenXR loader is missing beside the game.");
    PFN_xrEnumerateInstanceExtensionProperties list = nullptr;
    PFN_xrCreateInstance make = nullptr;
    find(nullptr, "xrEnumerateInstanceExtensionProperties", (PFN_xrVoidFunction *)&list), find(nullptr, "xrCreateInstance", (PFN_xrVoidFunction *)&make);
    uint32_t n = 0;
    if (!list || !make || list(nullptr, 0, &n, nullptr) < 0 || !n) return settle(), no("No program for a headset is set up on this computer (SteamVR, Meta Quest Link, Monado and the like).");
    XrExtensionProperties none{};
    none.type = XR_TYPE_EXTENSION_PROPERTIES;
    std::vector<XrExtensionProperties> e(n, none);
    list(nullptr, n, &n, e.data());
    const auto has = [&](const char *q) { return std::any_of(e.begin(), e.end(), [&](const XrExtensionProperties &x) { return !strcmp(x.extensionName, q); }); };
    if (!has("XR_KHR_opengl_enable")) return settle(), no("The program of this headset does not take pictures made with OpenGL. SteamVR does.");
    std::vector<const char *> want{"XR_KHR_opengl_enable"};
    const bool masks = has("XR_KHR_visibility_mask");
    if (masks) want.push_back("XR_KHR_visibility_mask");
    if (const char *q = platGraphicsExtension()) {
      if (!has(q)) return settle(), no(std::string("The program of this headset lacks ") + q);
      want.push_back(q);
    }
    XrInstanceCreateInfo c{};
    c.type = XR_TYPE_INSTANCE_CREATE_INFO;
    snprintf(c.applicationInfo.applicationName, sizeof c.applicationInfo.applicationName, "Forest City");
    c.applicationInfo.apiVersion = (XrVersion)1 << 48;  // 1.0: what every runtime speaks
    c.enabledExtensionCount = (uint32_t)want.size(), c.enabledExtensionNames = want.data();
    const XrResult r = make(&c, &instance);
    settle();
    if (r < 0) return instance = nullptr, no(fmt("The program of the headset did not start (OpenXR %d).", r));
    bool all = true;
#define X(F) all &= find(instance, "xr" #F, (PFN_xrVoidFunction *)&F) >= 0 && F;
    XR_CALLS(X)
#undef X
    if (masks) find(instance, "xrGetVisibilityMaskKHR", (PFN_xrVoidFunction *)&GetVisibilityMaskKHR);
    if (!all) return close(), no("The program of this headset is not complete.");
    XrInstanceProperties p{};
    p.type = XR_TYPE_INSTANCE_PROPERTIES;
    if (GetInstanceProperties(instance, &p) >= 0) name = p.runtimeName;
    return true;
  }
  static XrSwapchainImageBaseHeader *plain(XrSwapchainImageOpenGLKHR *p) { return (XrSwapchainImageBaseHeader *)p; }
  bool chainOf(Chain &c, int w, int h, int64_t format) {
    XrSwapchainCreateInfo i{};
    i.type = XR_TYPE_SWAPCHAIN_CREATE_INFO;
    i.usageFlags = 1 | 0x20;  // drawn into, sampled
    i.format = format;
    i.sampleCount = i.faceCount = i.arraySize = i.mipCount = 1;
    i.width = c.w = w, i.height = c.h = h;
    uint32_t n = 0;
    if (CreateSwapchain(session, &i, &c.c) < 0 || EnumerateSwapchainImages(c.c, 0, &n, nullptr) < 0) return false;
    XrSwapchainImageOpenGLKHR none{};
    none.type = XR_TYPE_SWAPCHAIN_IMAGE_OPENGL_KHR;
    c.image.assign(n, none);
    if (EnumerateSwapchainImages(c.c, n, &n, plain(c.image.data())) < 0) return false;
    settle();
    c.fb.resize(n);
    glGenFramebuffers((GLsizei)n, c.fb.data());
    for (uint32_t k = 0; k < n; k++) {
      glBindFramebuffer(GL_FRAMEBUFFER, c.fb[k]);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, c.image[k].image, 0);
      if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) return false;
    }
    return true;
  }
  void masks() {
    if (!GetVisibilityMaskKHR) return;
    for (int i = 0; i < 2; i++) {
      XrVisibilityMaskKHR m{};
      m.type = XR_TYPE_VISIBILITY_MASK_KHR;
      const auto ask = [&] { return GetVisibilityMaskKHR(session, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, i, XR_VISIBILITY_MASK_TYPE_HIDDEN_TRIANGLE_MESH_KHR, &m); };
      if (ask() < 0 || !m.indexCountOutput || !m.vertexCountOutput) continue;
      std::vector<XrVector2f> v(m.vertexCountOutput), out;
      std::vector<uint32_t> k(m.indexCountOutput);
      m.vertexCapacityInput = (uint32_t)v.size(), m.indexCapacityInput = (uint32_t)k.size(), m.vertices = v.data(), m.indices = k.data();
      if (ask() < 0) continue;
      for (uint32_t q : k)
        if (q < v.size()) out.push_back(v[q]);
      settle();
      GLuint b = 0;
      glGenVertexArrays(1, &mask[i]), glGenBuffers(1, &b);
      glBindVertexArray(mask[i]);
      glBindBuffer(GL_ARRAY_BUFFER, b);
      glBufferData(GL_ARRAY_BUFFER, out.size() * sizeof(XrVector2f), out.data(), GL_STATIC_DRAW);
      glEnableVertexAttribArray(0);
      glVertexAttribPointer(0, 2, GL_FLOAT, 0, 8, nullptr);
      maskN[i] = (int)out.size() / 3 * 3;
    }
  }
  // Asked for again and again while VR is on: does something only every few seconds.
  bool start(double now) {
    if (open()) return true;
    if (now < again) return false;
    again = now + 4;
    if (!load()) return again = 1e18, false;  // comes back when he turns it off and on
    XrSystemGetInfo g{};
    g.type = XR_TYPE_SYSTEM_GET_INFO, g.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
    const XrResult got = GetSystem(instance, &g, &system);
    if (got < 0) {
      settle();
      const std::string s = got == XR_ERROR_FORM_FACTOR_UNAVAILABLE ? "The headset is not connected, or asleep." : fmt("No headset found (OpenXR %d).", got);
      if (why != s) no(s);
      if (got == XR_ERROR_INSTANCE_LOST) close();
      return false;
    }
    XrSystemProperties sp{};
    sp.type = XR_TYPE_SYSTEM_PROPERTIES;
    if (GetSystemProperties(instance, system, &sp) >= 0) name = std::string(sp.systemName) + ", " + name;
    XrGraphicsRequirementsOpenGLKHR need{};
    need.type = XR_TYPE_GRAPHICS_REQUIREMENTS_OPENGL_KHR;
    GetOpenGLGraphicsRequirementsKHR(instance, system, &need);  // has to be asked, or there is no session
    XrViewConfigurationView size[2] = {};
    size[0].type = size[1].type = XR_TYPE_VIEW_CONFIGURATION_VIEW;
    uint32_t n = 0;
    if (EnumerateViewConfigurationViews(instance, system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 2, &n, size) < 0 || n != 2) return close(), no("This headset has no two eyes.");
    XrEnvironmentBlendMode modes[8];
    if (EnumerateEnvironmentBlendModes(instance, system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 8, &n, modes) >= 0 && n) blend = modes[0];
    alignas(16) char bind[128];
    XrSessionCreateInfo c{};
    c.type = XR_TYPE_SESSION_CREATE_INFO, c.next = binding(bind), c.systemId = system;
    const XrResult made = CreateSession(instance, &c, &session);
    settle();
    if (made < 0) return session = nullptr, close(), again = 1e18, no(fmt("The headset did not take the game's pictures (OpenXR %d, OpenGL %s).", made, (const char *)glGetString(GL_VERSION)));
    XrReferenceSpaceCreateInfo s{};
    s.type = XR_TYPE_REFERENCE_SPACE_CREATE_INFO, s.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL, s.poseInReferenceSpace.orientation.w = 1;
    int64_t have[64], use = 0;
    EnumerateSwapchainFormats(session, 64, &n, have);
    for (int64_t f : {(int64_t)GL_SRGB8_ALPHA8, (int64_t)GL_RGBA8})  // finished colours either way. The first says so to the runtime
      if (!use && std::find(have, have + std::min(n, 64u), f) != have + std::min(n, 64u)) use = f;
    const int cap = std::max(1024, (int)size[0].maxImageRectWidth);
    w = std::min((int)size[0].recommendedImageRectWidth, cap), h = std::min((int)size[0].recommendedImageRectHeight, std::max(1024, (int)size[0].maxImageRectHeight));
    if (!use || CreateReferenceSpace(session, &s, &space) < 0 || !chainOf(chain[0], w, h, use) || !chainOf(chain[1], w, h, use) || !chainOf(chain[2], SW, SH, use))
      return close(), again = 1e18, no("The headset gave the game nothing to draw into.");
    fullW = w, fullH = h, linear = use == GL_SRGB8_ALPHA8;
    masks();
    settle();
    why.clear(), moved = true;
    fprintf(stderr, "VR: %s, %d x %d an eye\n", name.c_str(), w, h);
    return true;
  }
  static const void *binding(char *b) {
    void *g[5] = {};
    platGraphics(g);
#ifdef _WIN32
    auto *o = new (b) XrGraphicsBindingOpenGLWin32KHR{};
    o->type = XR_TYPE_GRAPHICS_BINDING_OPENGL_WIN32_KHR, o->hDC = g[0], o->hGLRC = g[1];
#else
    auto *o = new (b) XrGraphicsBindingOpenGLXlibKHR{};
    o->type = XR_TYPE_GRAPHICS_BINDING_OPENGL_XLIB_KHR, o->xDisplay = g[0], o->visualid = (uint32_t)(size_t)g[1], o->glxFBConfig = g[2], o->glxDrawable = (unsigned long)(size_t)g[3], o->glxContext = g[4];
#endif
    return o;
  }
  void close() {
    if (fake) return;
    for (int i = 0; i < 2; i++) {
      if (mask[i]) glDeleteVertexArrays(1, &mask[i]);
      mask[i] = 0, maskN[i] = 0;
    }
    for (Chain &c : chain) {
      if (!c.fb.empty()) glDeleteFramebuffers((GLsizei)c.fb.size(), c.fb.data());
      if (c.c) DestroySwapchain(c.c);
      c = Chain();
    }
    if (space) DestroySpace(space);
    if (session) DestroySession(session);
    if (instance && DestroyInstance) DestroyInstance(instance);
    space = nullptr, session = nullptr, instance = nullptr, system = 0;
    begun = framed = lost = false;
    settle();
  }
  void events() {
    for (int i = 0; i < 40; i++) {
      XrEventDataBuffer e;
      e.type = XR_TYPE_EVENT_DATA_BUFFER, e.next = nullptr;
      if (PollEvent(instance, &e) != XR_SUCCESS) break;
      if (e.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) lost = true;
      if (e.type == XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING && ((XrEventDataReferenceSpaceChangePending *)&e)->referenceSpaceType == XR_REFERENCE_SPACE_TYPE_LOCAL) moved = true;
      if (e.type != XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED) continue;
      const XrSessionState s = ((XrEventDataSessionStateChanged *)&e)->state;
      if (s == XR_SESSION_STATE_READY) {
        XrSessionBeginInfo b{};
        b.type = XR_TYPE_SESSION_BEGIN_INFO, b.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
        begun = BeginSession(session, &b) >= 0;
      }
      if (s == XR_SESSION_STATE_STOPPING) EndSession(session), begun = false;
      if (s == XR_SESSION_STATE_EXITING) sent = true;
      if (s == XR_SESSION_STATE_EXITING || s == XR_SESSION_STATE_LOSS_PENDING) lost = true;
    }
  }

  // ---- one picture ----
  static vec3 ours(XrVector3f v) { return {-v.z, v.y, v.x}; }
  static quat ours(XrQuaternionf q) { return {-q.z, q.y, q.x, q.w}; }
  static XrPosef theirs(vec3 p, quat q) { return {{q.z, q.y, -q.x, q.w}, {p.z, p.y, -p.x}}; }
  // Waits for its beat. True: it wants a picture, and eye says from where.
  bool wait() {
    if (fake) return framed = true;
    events();
    if (lost) {
      const bool out = sent;
      close(), sent = false, again = out ? 1e18 : platNow() + 4;
      if (out) no("You have left the game in the headset. Turn VR off and on to go back in.");
      return false;
    }
    if (!begun) return settle(), false;
    XrFrameWaitInfo wi{};
    wi.type = XR_TYPE_FRAME_WAIT_INFO;
    XrFrameState s{};
    s.type = XR_TYPE_FRAME_STATE;
    XrFrameBeginInfo bi{};
    bi.type = XR_TYPE_FRAME_BEGIN_INFO;
    const XrResult r = WaitFrame(session, &wi, &s), b = r < 0 ? r : BeginFrame(session, &bi);
    if (b < 0) return lost = true, settle(), false;
    framed = true, when = s.predictedDisplayTime;
    if (s.predictedDisplayPeriod > 1000000) period = clampf(s.predictedDisplayPeriod * 1e-9f, 1 / 200.f, 1 / 30.f);
    XrViewLocateInfo l{};
    l.type = XR_TYPE_VIEW_LOCATE_INFO, l.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, l.displayTime = when, l.space = space;
    XrViewState st{};
    st.type = XR_TYPE_VIEW_STATE;
    XrView v[2] = {};
    v[0].type = v[1].type = XR_TYPE_VIEW;
    uint32_t n = 0;
    if (s.shouldRender && LocateViews(session, &l, &st, 2, &n, v) >= 0 && n == 2 && (st.viewStateFlags & 3) == 3) {
      seen = true;
      for (int i = 0; i < 2; i++) {
        view[i] = v[i];
        const XrFovf &f = v[i].fov;
        eye[i] = {ours(v[i].pose.position), qnorm(ours(v[i].pose.orientation)), tanf(f.angleLeft), tanf(f.angleRight), tanf(f.angleDown), tanf(f.angleUp)};
      }
    }
    settle();
    return s.shouldRender && seen;
  }
  bool seen = false;  // the head was found at least once. Lost for a moment, it stays where it was
  GLuint take(int k) {  // 0, 1: an eye, 2: the sheet
    Chain &c = chain[k];
    if (fake) {
      if (c.fb.empty()) {
        c.w = k < 2 ? w : SW, c.h = k < 2 ? h : SH, c.image.resize(1), c.fb.resize(1);
        c.image[0].image = makeTex(c.w, c.h, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glGenFramebuffers(1, &c.fb[0]), glBindFramebuffer(GL_FRAMEBUFFER, c.fb[0]);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, c.image[0].image, 0);
      }
      return c.at = 0, c.fb[0];
    }
    XrSwapchainImageAcquireInfo a{};
    a.type = XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO;
    XrSwapchainImageWaitInfo wi{};
    wi.type = XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO, wi.timeout = 0x7fffffffffffffffLL;
    uint32_t n = 0;
    if (AcquireSwapchainImage(c.c, &a, &n) < 0) return lost = true, settle(), c.at = -1, 0;
    if (WaitSwapchainImage(c.c, &wi) < 0) lost = true;
    settle();
    c.at = (int)n;
    return c.fb[n];
  }
  GLuint at(int k) const { return chain[k].at >= 0 ? chain[k].fb[chain[k].at] : 0; }
  GLuint picture(int k) const { return chain[k].at >= 0 ? chain[k].image[chain[k].at].image : 0; }
  // Everything taken goes back, and the picture is shown. eyes: the two are there; sheet: so wide and high in metres, there; glass: one sees through it.
  void show(bool eyes, bool sheet, vec3 p, quat q, vec2 size, bool glass) {
    if (fake || !framed) return void(framed = false);
    for (Chain &c : chain)
      if (c.at >= 0) {
        XrSwapchainImageReleaseInfo r{};
        r.type = XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO;
        ReleaseSwapchainImage(c.c, &r), c.at = -1;
      }
    XrCompositionLayerProjectionView v[2] = {};
    for (int i = 0; i < 2; i++) {
      v[i].type = XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW, v[i].pose = view[i].pose, v[i].fov = view[i].fov;
      v[i].subImage.swapchain = chain[i].c, v[i].subImage.imageRect.extent = {w, h};
    }
    XrCompositionLayerProjection a{};
    a.type = XR_TYPE_COMPOSITION_LAYER_PROJECTION, a.space = space, a.viewCount = 2, a.views = v;
    XrCompositionLayerQuad b{};
    b.type = XR_TYPE_COMPOSITION_LAYER_QUAD, b.space = space, b.layerFlags = glass ? 2 : 0;  // 2: with its alpha
    b.subImage.swapchain = chain[2].c, b.subImage.imageRect.extent = {SW, SH};
    b.pose = theirs(p, q), b.size = {size.x, size.y};
    const XrCompositionLayerBaseHeader *l[2];
    XrFrameEndInfo e{};
    e.type = XR_TYPE_FRAME_END_INFO, e.displayTime = when, e.environmentBlendMode = blend, e.layers = l;
    if (eyes) l[e.layerCount++] = (XrCompositionLayerBaseHeader *)&a;
    if (sheet) l[e.layerCount++] = (XrCompositionLayerBaseHeader *)&b;
    const XrResult r = EndFrame(session, &e);
    if (r < 0) fprintf(stderr, "VR: xrEndFrame %d\n", r), bad++;
    else bad = 0;
    if (r == XR_ERROR_SESSION_LOST || r == XR_ERROR_INSTANCE_LOST || bad > 20) lost = true;
    framed = false;
    settle();
  }
  int bad = 0;
};
#endif
