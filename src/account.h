// ============================================================================
//  26b. THE ACCOUNT
//      Making an account and signing in without leaving the game: the pages
//      behind MULTIPLAYER, what is typed there, and what the website is asked.
//      Passwords and codes go to the website alone, stay out of every string,
//      file and message, and are overwritten once they have served. What the
//      website gives back, a session, goes to the server of the worlds, which
//      ends it and gives the game a key of its own (net.h).
// ============================================================================

struct Account {
  enum Page { NONE, CREATE, CODE, ENTRY, NAME } page = NONE;
  enum Id { EMAIL, PASS, SHORT, CALLED, SHOW, TERMS, READ, LISTED, GO, AGAIN, FORGOT, BROWSER };  // SHORT: the mailed code
  struct Row {
    int id;
    const char *name;
  };
  std::string email, name, note;
  bool bad = false;  // note: something went wrong, rather than well
  Secret pass, code;
  bool show = false, terms = false, listed = true;
  bool own = false, fresh = false;  // CODE: he has to choose a password there; the account has just been made
  int at = 0, codeRow = 0;
  Page codeFrom = NONE;
  int browserRow = -1;  // opened from Sign in
  bool live = false;  // the page is before him, so the keys are for it

  bool open() const { return page != NONE && (net.phase == Net::OFF || net.phase == Net::NAMING); }
  bool busy() const { return waiting; }
  static bool field(int id) { return id <= CALLED; }
  static bool tick(int id) { return id == SHOW || id == TERMS || id == LISTED; }
  bool ticked(int id) const { return id == SHOW ? show : id == TERMS ? terms : listed; }
  std::vector<Row> rows() const {
    switch (page) {
      case CREATE: return {{EMAIL, "EMAIL"}, {PASS, "PASSWORD"}, {SHOW, "Show password"}, {TERMS, "I accept the terms of service"}, {READ, "READ THE TERMS"}, {GO, "CREATE ACCOUNT"}};
      case CODE:
        if (own) return {{SHORT, "CODE"}, {PASS, "NEW PASSWORD"}, {SHOW, "Show password"}, {GO, "CONTINUE"}, {AGAIN, "SEND A NEW CODE"}};
        return {{SHORT, "CODE"}, {GO, "CONTINUE"}, {AGAIN, "SEND A NEW CODE"}};
      case ENTRY: return {{EMAIL, "EMAIL"}, {PASS, "PASSWORD"}, {SHOW, "Show password"}, {GO, "SIGN IN"}, {FORGOT, "SEND A PASSWORD RESET CODE"}, {BROWSER, "SIGN IN WITH BROWSER"}};
      case NAME: return {{CALLED, "NAME"}, {LISTED, "List my name on the website"}, {GO, "CONTINUE"}};
      default: return {};
    }
  }
  const char *title() const {
    return page == CREATE ? "CREATE ACCOUNT" : page == CODE ? "CHECK YOUR EMAIL" : page == NAME ? "CHOOSE A PLAYER NAME" : "SIGN IN";
  }
  std::string text() const {
    if (waiting) return "One moment ...";
    switch (page) {
      case CREATE: return "We will email you a code. Choose a password with 8 to 128 characters.";
      case CODE:
        return fresh ? "Check " + email + " for a code. If you already have an account, request a new code or go back and sign in."
                     : (own ? "If " + email + " has an account, we sent a code. Enter it and choose a new password with 8 to 128 characters." : "If " + email + " has an account, we sent a new code. Older codes no longer work.");
      case NAME: return "Everyone can see this name. Use 3 to 20 letters or numbers. You can use a nickname.";
      default: return "Use your forestcity519.ca account. You will stay signed in on this computer.";
    }
  }

  // ---- going from page to page ----
  void turn(Page p, const std::string &s = "", bool wrong = false) {
    if (p == CODE && page != CODE) codeFrom = page, codeRow = at;
    page = p, at = 0, note = s, bad = wrong;
    show = false;
  }
  void create() { clean(), fresh = false, turn(CREATE); }
  void entry(const std::string &s = "", bool wrong = false) {
    clean(), turn(ENTRY, s, wrong);
    if (!email.empty()) at = 1;
  }
  void back() {
    if (waiting) return cancel(), note.clear();
    if (page == NAME) net.leave();
    if (page == CODE) {
      code.wipe();
      if (codeFrom == CREATE) turn(CREATE);
      else entry();
      at = codeRow;
      return;
    }
    close();
  }
  void close() {  // nothing typed is kept but the address
    if (waiting) cancel();
    if (page == NAME && net.phase == Net::NAMING) net.leave();
    clean();
    turn(NONE);
    browserRow = -1, live = false;
  }
  void quit() {  // the program ends, and no thread may outlive what it writes to
    close();
    if (!session.empty()) giveBack();
    for (int i = 0; i < 150 && bin.busy(); i++) usleep(10000);
    bin.hang();
  }

  // ---- once a picture ----
  void frame() {
    if (net.phase != Net::SIGNIN && net.phase != Net::CALLING) browserRow = -1;
    if (waiting && !web.busy()) waiting = false, web.hang(), landed();
    if (net.asks) {
      net.asks = false, session.clear();
      const std::string was = name;
      turn(NAME, net.wrong, true);
      listed = net.listed, name = was;
    }
    if (net.expired && live && net.phase == Net::OFF) {  // told when he looks: it may have come out in the middle of a game
      net.expired = false, net.note.clear();
      entry("This computer is no longer signed in. Please sign in again.");
    }
    if (net.phase == Net::LOBBY || net.phase == Net::JOINING || net.phase == Net::IN) {
      session.clear(), net.expired = false;
      if (page != NONE) clean(), name.clear(), turn(NONE);
    } else if (net.phase == Net::OFF || net.phase == Net::SIGNIN) {
      if (!session.empty()) giveBack();
      if (net.phase == Net::SIGNIN) {
        if (page != NONE) turn(NONE);
      } else if (page != NONE && !net.note.empty()) {
        const std::string s = net.note;
        net.note.clear();
        entry(s, true);
      } else if (page == NAME)
        turn(NONE);
    }
  }

  // ---- typing: text as the keyboard makes it, so every layout has its @; k is the place of the key, for those without a letter ----
  bool key(int k, bool down, const char *text) {  // true: the game does not get this key
    const bool again = down && k >= 0 && k < 128 && held[k];
    if (k >= 0 && k < 128) held[k] = down;
    if (k == 128) shift = down;
    if (gamesPage.typing && down) return gamesPage.key(k, again, text);
    if (trouble.live && again && (k == 36 || k == 76)) return true;  // the ENTER that ended the writing does not also send
    if (trouble.typing() && down && trouble.key(k, again, text)) return true;
    if (!live || !open() || !down) return false;
    const auto r = rows();
    at = std::min(at, (int)r.size() - 1);
    const int id = r[at].id, n = (int)r.size();
    if (k == 53) {
      if (!again) back();
    } else if (waiting) {
    } else if (k == 48 || k == 125 || k == 126)
      at = (at + (k == 126 || (k == 48 && shift) ? n - 1 : 1)) % n;
    else if (k == 36 || k == 76) {
      if (again) return true;
      if (!field(id)) press(id);
      else if (at + 1 < n && field(r[at + 1].id)) at++;
      else press(GO);
    } else if (k == 51) {
      if (Secret *s = secret(id)) s->rub();
      else if (std::string *s = line(id); s && !s->empty()) {
        while (s->size() > 1 && (s->back() & 0xc0) == 0x80) s->pop_back();
        s->pop_back();
      }
    } else if (text && *text) {
      if (field(id)) put(id, text, strlen(text));
      else if (*text == ' ' && !again) press(id);
    }
    return true;
  }
  void let() { memset(held, 0, sizeof held), shift = false; }  // the window has lost the keyboard
  bool wants() const { return gamesPage.typing || trouble.typing() || (live && open() && !waiting && at < (int)rows().size() && field(rows()[at].id)); }  // something pasted
  void paste(const std::string &s) {
    if (gamesPage.typing) return gamesPage.put(s);
    if (trouble.typing()) return trouble.put(s);
    if (wants()) put(rows()[at].id, s.data(), std::min<size_t>(s.size(), 1024));
  }
  void click(int i) {
    const auto r = rows();
    if (waiting || i < 0 || i >= (int)r.size()) return;
    at = i;
    if (!field(r[i].id)) press(r[i].id);
  }

  Secret *secret(int id) { return id == PASS ? &pass : id == SHORT ? &code : nullptr; }
  std::string *line(int id) { return id == EMAIL ? &email : id == CALLED ? &name : nullptr; }

 private:
  bool waiting = false, shift = false, held[128] = {};
  std::string session;  // of the website, until the server of the worlds has it in hand
  // What the job found, read once it is over. KEPT: the code was his real password. SET: the new password is set, and yet he is not in.
  enum End { FAILED, MAILED, CHOOSE, IN, KEPT, SET } end = FAILED;
  std::string said;
  bool sending = false;  // the job only sends a code
  Web web, bin;          // bin: gives a session back that nobody took. Last, so that they end before what their jobs write to

  void cancel() {
    web.hang(), waiting = false;
    if (end == IN || end == KEPT) session.swap(said);  // it had just come: frame() gives it back
    said.clear();
  }

  void clean() { pass.wipe(), code.wipe(), own = false; }
  void put(int id, const char *p, size_t n) {
    Secret *s = secret(id);
    std::string *l = line(id);
    bool lost = false;
    for (size_t i = 0; i < n;) {
      unsigned c = 0;
      const size_t k = letter(p + i, n - i, c);
      if (!k) {
        lost = true, i++;
        continue;
      }
      const bool plain = c >= 32 && (c < 127 || c > 159) && !(c >= 0xf700 && c < 0xf900);  // the last: how macOS writes arrow keys
      if (plain && s) lost |= !s->add(p + i, k);
      if (plain && id == EMAIL && c > 32 && c < 127 && l->size() < 255) l->append(p + i, k);
      if (plain && id == CALLED && c < 256 && letters(l->data(), l->size()) < 20) l->append(p + i, k);
      i += k;
    }
    note.clear();
    if (lost && s) note = "Not all of that could be read. Please type it again.", bad = true, s->wipe();  // never another password than he thinks
  }
  // One well formed UTF-8 letter: its length and number, or 0.
  static size_t letter(const char *p, size_t n, unsigned &c) {
    const unsigned char a = (unsigned char)p[0];
    const size_t k = a < 0x80 ? 1 : a >= 0xc2 && a < 0xe0 ? 2 : (a & 0xf0) == 0xe0 ? 3 : a >= 0xf0 && a < 0xf5 ? 4 : 0;
    if (!k || k > n) return 0;
    c = k == 1 ? a : a & (0x7f >> k);
    for (size_t i = 1; i < k; i++) {
      if ((p[i] & 0xc0) != 0x80) return 0;
      c = c << 6 | (p[i] & 0x3f);
    }
    return (k == 3 && c < 0x800) || (k == 4 && c < 0x10000) || (c >= 0xd800 && c < 0xe000) || c > 0x10ffff ? 0 : k;
  }
  bool no(const char *s, int id) {
    note = s, bad = true;
    const auto r = rows();
    for (size_t i = 0; i < r.size(); i++)
      if (r[i].id == id) at = (int)i;
    return false;
  }
  bool address() {
    const size_t a = email.find('@');
    if (a == std::string::npos || !a || email.find('@', a + 1) != std::string::npos || email.find('.', a + 2) == std::string::npos || email.back() == '.') return no("Please type your email address.", EMAIL);
    for (char &c : email) c = (char)tolower((unsigned char)c);
    return true;
  }
  bool chosen() {
    pass.trim();
    return (pass.letters() >= 8 && pass.letters() <= 128) || no("The password needs 8 to 128 characters.", PASS);
  }
  void press(int id) {
    snd.play(SX_CLICK, .30f, 0, 1.8f);
    if (id == SHOW) show = !show;
    else if (id == TERMS) terms = !terms, note.clear();
    else if (id == LISTED) listed = !listed;
    else if (id == READ) {
      if (!Net::show(Web::site() + "/terms/")) no("The browser could not be opened. The terms are on forestcity519.ca/terms.", READ);
    } else if (id == BROWSER) {
      const int row = at;
      close(), browserRow = row, net.call();
    } else if (id == AGAIN || id == FORGOT) {
      if (address()) work(true, [this] { mail(); });
    } else if (page == NAME) {
      while (!name.empty() && name.back() == ' ') name.pop_back();
      if (letters(name.data(), name.size()) < 3) no("Three to twenty letters or numbers, please.", CALLED);
      else note.clear(), net.christen(name, listed);
    } else if (page == CREATE) {
      if (!address() || !chosen()) return;
      if (!terms) return (void)no("Accept the terms of service to create an account.", TERMS);
      work(false, [this] { sign(); });
    } else if (page == CODE) {
      code.trim();
      if (!code.n) return (void)no("Please type the code from the mail.", SHORT);
      if (chosen()) work(false, [this] { enter(code, true); });
    } else {
      pass.trim();
      if (address() && (pass.n || no("Please type your password.", PASS))) work(false, [this] { enter(pass, false); });
    }
  }

  // ---- what the website is asked, on the thread of web: while it runs, nothing typed changes ----
  void work(bool mailing, std::function<void()> f) {
    note.clear(), said.clear();
    end = FAILED, sending = mailing, waiting = true;
    web.start(std::move(f));
  }
  int post(const char *method, const std::string &path, const std::string &bearer, std::string &body, Js &to) {
    std::string s;
    const int status = web.ask(method, "/api" + path, bearer, body, s);
    to = Js::read(s);
    wipe(s);
    return status;
  }
  static std::string body() {
    std::string s;
    s.reserve(4096);  // more than all of it, each letter escaped: it must not move with a password inside
    return s;
  }
  void sign() {
    std::string b = body();
    Js a;
    b += "{\"email\":" + Js::quote(email) + ",\"locale\":\"en-CA\",\"terms\":true}";
    const int s = post("POST", "/users-open-account", "", b, a);
    if (s / 100 == 2) end = MAILED;
    else said = why(s, a);
  }
  void mail() {
    std::string b = body();
    Js a;
    b += "{\"email\":" + Js::quote(email) + ",\"locale\":\"en-CA\"}";
    const int s = post("POST", "/users-forgot-password", "", b, a);
    if (s / 100 == 2) end = MAILED;
    else said = why(s, a);
  }
  int local(const Secret &with, Js &a) {
    std::string b = body();
    b += "{\"strategy\":\"local\",\"email\":" + Js::quote(email) + ",\"password\":";
    with.quote(b);
    b += "}";
    return post("POST", "/authentication", "", b, a);
  }
  // A mailed code is the account's password for a moment: it only allows to set a real one, and that one then signs in.
  void enter(const Secret &with, bool coded) {
    Js a;
    int s = local(with, a);
    if (s / 100 != 2) return (void)(said = why(s, a, coded));
    if (a["passwordChange"].kind == Js::MAP) {
      if (!coded) return (void)(end = CHOOSE);  // the code, typed as the password
      const std::string id = a["passwordChange"]["userId"].s, may = a["accessToken"].s;
      for (char c : id + may)
        if (!isalnum((unsigned char)c) && !strchr("-_.", c)) return (void)(said = why(500, a));
      std::string b = body();
      b += "{\"action\":\"password-change\",\"locale\":\"en-CA\",\"oldPassword\":";
      with.quote(b);
      b += ",\"newPassword\":";
      pass.quote(b);
      b += "}";
      Js c;
      const int t = post("PATCH", "/users-settings/" + id, may, b, c);
      s = local(pass, a);  // decides: the website may set the password and still fail at the mail about it
      if (s / 100 != 2 && t / 100 != 2) return (void)(said = why(t, c, true));
      if (a["user"].kind != Js::MAP) {
        said = std::string("Your new password is set. ") + (s / 100 != 2 ? why(s, a) : a["authentication"]["mfaRequired"].n ? "This account signs in with a second step, so go on in the browser." : why(500, a));
        return (void)(end = SET);
      }
    } else if (coded && a["user"].kind == Js::MAP) {
      said = a["accessToken"].s;
      return (void)(end = KEPT);
    }
    if (a["user"].kind != Js::MAP) return (void)(said = a["authentication"]["mfaRequired"].n ? "This account signs in with a second step. Use the browser for that." : why(500, a));
    said = a["accessToken"].s;
    end = IN;
  }
  std::string why(int status, const Js &a, bool coded = false) const {
    if (!status) return web.why.empty() ? "The website does not answer." : web.why;
    const std::string &m = a["message"].s;
    static const std::pair<const char *, const char *> known[] = {
        {"invalid-password", "That code is wrong or has run out. Send a new one."},
        {"expired-temp-password", "That code has run out. Send a new one."},
        {"too-many-login-attempts", "Too many tries. Wait ten minutes, then try again."},
        {"too-many-requests", "Too many tries. Wait a quarter of an hour, then try again."},
        {"invalid-email-address", "No mail can be sent to that address. Is it spelled right?"},
        {"terms-required", "Accept the terms of service to create an account."},
        {"account-blocked", "This account is blocked."},
        {"sso-required", "This account signs in another way. Use the browser for that."},
        {"admin-sign-in-wrong-host", "This account signs in another way. Use the browser for that."},
        {"access-code-required", "New accounts need an invitation right now. Use the browser for that."},
        {"site-maintenance", "The website is being worked on. Try again later."},
        {"not-found", "The website takes no new accounts right now."}};
    if (m == "invalid-login") return coded ? known[0].second : "That email and password do not match.";
    for (auto &k : known)
      if (m == k.first) return k.second;
    if (status == 429) return known[3].second;
    if (status == 400 && !m.compare(0, 10, "validation")) return "The website did not take that. Please check what you typed.";
    return "The website is not working as it should. Try again later.";
  }
  void landed() {
    if (end == MAILED) {
      const bool made = !sending;
      code.wipe();
      if (made) fresh = true, own = false, turn(CODE);
      else {
        if (page == ENTRY) pass.wipe(), own = true;
        fresh = false;
        turn(CODE, "Use the code in the latest email.");
      }
    } else if (end == CHOOSE) {
      code.take(pass);
      own = true, fresh = false;
      turn(CODE, "That was the code from the mail. Choose a password of your own to go with it.");
      at = 1;
    } else if (end == IN) {
      entry();
      session.swap(said);
      wipe(said);
      net.enter(session);
    } else if (end == KEPT) {
      session.swap(said);
      entry("That is the password of this account already, and no code. Sign in with it.");
    } else if (end == SET)
      entry(said, true);
    else
      note = said.empty() ? why(0, Js()) : said, bad = true;
  }
  // The server of the worlds ends the session it was given. One it never took is ended here.
  void giveBack() {
    const std::string s = session;
    session.clear();
    bin.start([this, s] {
      std::string none, a;
      bin.ask("DELETE", "/api/authentication", s, none, a);
    });
  }
};
static Account account;
