// Inside Handset. A call travels with its subtitle. The street still hears the whole conversation.
  static int caller() { return gDash.line.empty() ? -1 : gDash.line.front().caller; }
  static int callingStory() { return caller() >= C_STORY ? (caller() - C_STORY) / 16 : -1; }
  static void call() {
    const auto &l = gDash.line.front();
    const int i = callingStory(), t = (int)gDash.lineT;
    ink.disc(150, 406, 32, c(0x184444));
    ink.ring(150, 406, 32, 2, c(mint, .66f));
    ink.icon(IC_PHONE, 150, 406, 32, c(mint));
    for (int k = 1; k <= 8; k++) {
      const float h = 4 + (9 - k) * (1.4f + sinf(gTime * 13 + 2 * k));
      for (int side : {-1, 1}) ink.box(148 + side * (39 + 8 * k), 406 - h, 4, 2 * h, 2, c(mint));
    }
    ink.fit(FN_CAPS, 25, 150, 466, c(snow), l.who, 238, 0);
    if (i >= 0 && i < (int)Stories::book().size())
      ink.fit(FN_BODY, 16, 150, 499, c(0xe5baff), Stories::book()[i]->title, 239, 0);
    ink.text(FN_BODY, 16, 150, 547, c(mint), fmt("On call    %d:%02d", t / 60, t % 60), 0);
  }
  static bool shelf() { return !gigs.row.empty() && gigs.row[0].does == Gigs::CHAPTER; }
  static bool chapter() { return stories.run_ && gigs.row.size() >= 3 && gigs.row[2].does == Gigs::TALEEND; }
  static int fromStory() { return std::max(0, (int)gigs.at - 3); }
  static void openStories() {
    stories.init();
    stories.sure = false;
    gigs.at = 0, gigs.title = "Stories";
    for (int i : stories.rows()) {
      if (i == callingStory()) gigs.at = gigs.row.size();
      gigs.row.push_back({Gigs::CHAPTER, Stories::book()[i]->title, nullptr, i});
    }
    gigs.row.push_back({Gigs::HOME, "Home", nullptr});
  }
  static void pickStory() {
    const int i = gigs.row[gigs.at].item;
    stories.row = (int)gigs.at;
    if (!Stories::on() || stories.running(i) || stories.all_[i].m.over()) {
      gigs.row.clear();
      return;
    }
    if (stories.steer(0, true, false, -1, -1)) {
      gigs.row.clear();
      if (!stories.far_(i)) gDash.hint("Marked on the map", 2);
    }
  }
  static void library() {
    const bool activeChapter = chapter();
    const int n = (int)gigs.row.size(), start = fromStory();
    const auto lilac = c(0xe0baff), pale = c(0xd2c8ee);
    ink.box(10, 10, 280, 579, 30, c(0x4d2864), c(0x0f102d));
    ink.icon(IC_STORY, 46, 75, 34, lilac);
    ink.text(FN_CAPS, 26, 73, 75, c(snow), "Stories");
    if (activeChapter) {
      const auto &r = *stories.run_;
      ink.fit(FN_CAPS, 21, 30, 127, lilac, r.story.title, 239);
      ink.fit(FN_BODY, 16, 30, 161, c(snow), fmt("%d. ", r.c + 1) + plainly(r.ch.title), 239);
      const auto goal = ink.fold(FN_BODY, 16, gDash.task, 235);
      for (int k = 0; k < std::min(5, (int)goal.size()); k++)
        ink.fit(FN_BODY, 16, 30, 202 + 20 * k, pale, goal[k], 235);
    } else {
      ink.text(FN_BODY, 15, 267, 76, pale, gigs.at == gigs.row.size() - 1 ? "" : fmt("%zu / %d", gigs.at + 1, n - 1), 1);
    }
    for (int k = start; k < std::min(n, start + 4); k++) {
      const bool on = (int)gigs.at == k;
      const float y = (activeChapter ? 342 : 131) + 48 * (k - start);
      const auto &a = gigs.row[k];
      const int i = a.item;
      ink.box(23, y - 21, 254, 42, 12, c(on ? 0xf6dbff : 0x281c46));
      if (i >= 0) {
        const auto &m = stories.all_[i].m;
        const unsigned colour = m.over() ? 0x89889a : stories.ready(i) ? 0x60e8c5 : 0xffb37f;
        ink.box(31, y - 12, 5, 24, 2, c(colour));
        ink.fit(FN_BODY, 14, 267, y, c(on ? 0x573475 : 0xe0baff), fmt("%d/%zu", m.n, Stories::book()[i]->chapter.size()), 36, 1);
      }
      ink.fit(FN_BODY, 17, 44, y, c(on ? night : snow), a.s, i >= 0 ? 181 : 221);
    }
    if (activeChapter) return footer(gigs.at == 0 ? "Keep going" : gigs.at == 2 ? "Leave chapter" : "Open");
    const int i = gigs.row[gigs.at].item;
    if (i < 0) return footer("Home");
    const auto &s = *Stories::book()[i];
    const auto &m = stories.all_[i].m;
    const auto *ch = stories.next(i);
    const bool live = stories.running(i), wait = Stories::on() && stories.far_(i);
    const bool pin = Stories::on() && !wait && !live && !stories.giver(i).none();
    const std::string title = !ch ? "Finished" : live ? "In progress" : !Stories::on() ? "Single player" :
        stories.ready(i) ? (ch->who >= 0 ? "See " + plainly(s.who[ch->who].name) : "Ready") : stories.why(i);
    ink.fit(FN_CAPS, 18, 28, 325, lilac, title, 244);
    if (ch) ink.fit(FN_BODY, 16, 28, 352, c(snow), fmt("%d. ", m.n + 1) + plainly(ch->title), 244);
    std::string text = !Stories::on() ? "Your stories wait in the game you play alone." : live ? gDash.task : s.about;
    if (wait && stories.sure) text = Stories::span(stories.left(i)) + ". You will wake up 90 minutes early for the trip.";
    float z = 16;
    auto lines = ink.fold(FN_BODY, z, text, 241);
    while (lines.size() > 7 && z > 12) lines = ink.fold(FN_BODY, --z, text, 241);
    for (int k = 0; k < std::min(7, (int)lines.size()); k++)
      ink.fit(FN_BODY, z, 28, 384 + k * 19, pale, lines[k], 241);
    footer(wait ? Stories::bar() ? Stories::bar() : stories.sure ? "Yes, wait" : "Pass time" : pin ? "Set map pin" : live ? "Keep going" : "Close");
  }
