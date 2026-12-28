#pragma once
// ============================================================================
//  17c. THE PLAYER'S OWN CHARACTER
//     Twenty-five small numbers: they go into the save and to other players as
//     they are. What he is (body, face, hair) only he changes; what he wears is
//     whatever was put on last, by himself, by a shop or by his karma.
//     The server checks against the same table: PERSON in src/player.js of
//     forestcity-519-server. New numbers go at the end of both.
// ============================================================================

struct Person {
  enum {
    FORM,
    OWN,
    FEM,
    TALL,
    BUILD,
    AGE,
    SKIN,
    HAIR,
    HAIRC,
    BEARD,
    GLASSES,
    TOP,
    TOPC,
    TOP2,
    LEGS,
    LEGSC,
    SHOE,
    SHOEC,
    HAT,
    HATC,
    FACE,
    EYES,
    MAKEUP,
    FRECKLES,
    SEED,
    N
  };
  // FORM 0: never made one, all is as in a game without this. OWN: wears his
  // own clothes whatever his karma. SEED: what else sets two alike apart,
  // rolled by surprise()
  int v[N] = {0,  0, 0, 4, 2, 0, 3, 0, 1, 3, 0, 1, 7,
              12, 1, 5, 0, 1, 1, 9, 0, 0, 0, 0, 7};
  static int most(int i);

  bool made() const;
  void mend();

  static const unsigned *skins();

  static const unsigned *hairs();

  static const unsigned *cloths();

  // The colour table of a number, or none.
  static const unsigned *paints(int i);
  float scale() const;

  // What he is, over whatever he wears.
  void body(Look &l) const;

  // His own clothes.
  Look own() const;

  // The hair he has now, wherever it is from.
  void hairOf(const Look &l);

  void surprise(Rng &r);

  std::string text() const;

  // From another player: all of it in order, or nobody. More than these is from
  // a newer game.
  static Person read(const Js &l);
};
