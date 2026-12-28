#pragma once
// ---- work by the shift: a door where he puts in four hours for honest money,
// see Env::live for what becomes of the time ----
struct Work {
  static constexpr float HOURS = 4;
  static constexpr long EASY =
      3; // times the real wage: money is to be fun to earn
  static constexpr int A_DAY = 2,
                       REST =
                           20 * 60; // shifts a day when he plays alone; seconds
                                    // of real time between two among others
  struct Job {
    const char *map, *what;
    vec2 at;
    int from, to; // hours it is open
    long wage; // an hour, before EASY. Ontario, end of 2026: nobody gets less
               // than 17.95
  };
  static const std::vector<Job> &jobs();

  int day = 0, shifts = 0; // of his own game, in the save
  long long last = 0; // when he last worked among others, seconds since 1970.
                      // In the save: a new start of the game must not pay again
  static vec3 at(const Job &j);
  void init() const;

  void step();

  void offer(const Job &j);

  static void paid(long pay, const std::string &line);
};
extern Work work;
