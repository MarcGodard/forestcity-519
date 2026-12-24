// ---- the note in the corner about clips ----
struct ClipPage {
  // ---- over the picture while he plays: saving, saved, and that something is worth it ----
  void corner(float dt, bool tape) {
    static float a = 0;
    std::string big, small_;
    float share = -1;
    const bool sorry = clips.say == Clips::SORRY && clips.sayT < 8, saved = clips.say == Clips::SAVED && clips.sayT < 9, busy = clips.left > 0;
    if (sorry) big = "NO CLIP", small_ = clips.news;
    else if (busy) big = clips.left > 1 ? fmt("SAVING %d CLIPS", (int)clips.left) : std::string("SAVING THE CLIP"), share = clips.share();
    else if (saved) big = "CLIP SAVED", small_ = "In your videos, in the folder Forest City";
    const bool there = !big.empty() || !small_.empty();
    static std::string b_, s_;
    static float sh = -1;
    if (there) b_ = big, s_ = small_, sh = share;
    a = damp(a, there ? 1.f : 0.f, 9, dt);
    if (a < .02f) return;
    Ink::Dim d(ink, a);
    const auto set = hud.set(17, s_, 330);
    float w = b_.empty() ? 0 : ink.width(FN_STEN, 20, b_);
    for (auto &l : set) w = std::max(w, hud.lineW(l, 17));
    w += 28;
    const float h = (b_.empty() ? 8 : 34) + (s_.empty() ? 0 : set.size() * 23.f) + (sh >= 0 ? 10 : 0), x = ink.W - 28 - w, y = tape ? ink.H * .085f + 52 : hud.cornerY + 34;
    ink.plate(x, y, w, h, .82f, 8);
    float yy = y + 18;
    if (!b_.empty()) ink.text(FN_STEN, 20, x + 14, yy, Ink::C(b_[0] == 'N' ? 0xff8a6a : Ink::CAB), b_), yy += 23;
    if (sh >= 0) ink.box(x + 14, yy - 8, w - 28, 5, 2, Ink::C(0x34313b)), ink.box(x + 14, yy - 8, std::max(5.f, (w - 28) * sh), 5, 2, Ink::C(Ink::GO));
    if (!s_.empty())
      for (auto &l : set) hud.lay(l, x + 14, yy, 17, Ink::C(Ink::PAPER)), yy += 23;
    if (!tape) hud.take(x, y, w, h);
  }
};
static ClipPage &clipPage = *new ClipPage;
