#pragma once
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
  int at = 0;
  bool live = false;  // the page is before him, so the keys are for it

  bool open() const;
  bool busy() const;
  static bool field(int id);
  static bool tick(int id);
  bool ticked(int id) const;
  std::vector<Row> rows() const;










  const char *title() const;


  std::string text() const;











  // ---- going from page to page ----
  void turn(Page p, const std::string &s = "", bool wrong = false);



  void create();
  void entry(const std::string &s = "", bool wrong = false);



  void back();









  void close();






  void quit();






  // ---- once a picture ----
  void frame();



























  // ---- typing: text as the keyboard makes it, so every layout has its @; k is the place of the key, for those without a letter ----
  bool key(int k, bool down, const char *text);
































  void let();  // the window has lost the keyboard
  bool wants() const;  // something pasted
  void paste(const std::string &s);




  void click(int i);






  Secret *secret(int id);
  std::string *line(int id);

 private:
  bool waiting = false, shift = false, held[128] = {};
  std::string session;  // of the website, until the server of the worlds has it in hand
  // What the job found, read once it is over. KEPT: the code was his real password. SET: the new password is set, and yet he is not in.
  enum End { FAILED, MAILED, CHOOSE, IN, KEPT, SET } end = FAILED;
  std::string said;
  bool sending = false;  // the job only sends a code
  Web web, bin;          // bin: gives a session back that nobody took. Last, so that they end before what their jobs write to

  void cancel();





  void clean();
  void put(int id, const char *p, size_t n);



















  // One well formed UTF-8 letter: its length and number, or 0.
  static size_t letter(const char *p, size_t n, unsigned &c);










  bool no(const char *s, int id);






  bool address();





  bool chosen();



  void press(int id);



























  // ---- what the website is asked, on the thread of web: while it runs, nothing typed changes ----
  void work(bool mailing, std::function<void()> f);




  int post(const char *method, const std::string &path, const std::string &bearer, std::string &body, Js &to);






  static std::string body();




  void sign();







  void mail();







  int local(const Secret &with, Js &a);






  // A mailed code is the account's password for a moment: it only allows to set a real one, and that one then signs in.
  void enter(const Secret &with, bool coded);






























  std::string why(int status, const Js &a, bool coded = false) const;






















  void landed();



























  // The server of the worlds ends the session it was given. One it never took is ended here.
  void giveBack();







};
extern  Account account;
