// From pictures: CF plans (Retail Insider 2020, accessibility plan 2025,
// Maplevia 2026), 2016 renovation gallery, London 2026 aerial. Bay depths
// estimated. Survey coordinates are pixels on the rotated city aerial.
const Mall &Mall::masonUpper() {
  static const Mall plan = [] {
    Mall m(15344, "MASONVILLE PLACE", {-2368, -4695}, {625, 470}, .309375f, -66.7f, 9.7f, 6.7f);
    m.rise = 5.9f;
    m.X.m[13] += m.rise;
    m.doors = {{{402, 343}, 8, "MASONVILLE PLACE  1"}, {{844, 268}, 8, "MASONVILLE PLACE  2"}};
    m.court = {782, 398}, m.desk = {707, 484}, m.square = {538, 493};
    m.lights = {{{384, 487}, 4.6f, 4.6f, 1.7f, 2}, {{450, 487}, 4.6f, 4.6f, 1.7f, 2},
                {{538, 493}, 10, 3.5f, 0, 3}, {{609, 487}, 4.6f, 4.6f, 1.7f, 2}, {{674, 487}, 4.6f, 4.6f, 1.7f, 2},
                {{735, 465}, 7.6f, 4.7f, 1.8f, 1, -PI / 4}, {{773, 402}, 9.2f, 5.3f, 2, 1, -PI / 4},
                {{538, 591}, 4, 3.7f, 0, 3}, {{751, 591}, 4, 3.7f, 0, 3},
                {{583, 703}, 14, 3, 0, 3}, {{705, 703}, 15, 3, 0, 3}};
    m.hall({{191, 384}, {231, 384}, {335, 488}, {699, 488}, {807, 380}, {853, 291}});
    m.hall({{404, 347}, {300, 451}});
    m.hall({{538, 490}, {538, 703}, {754, 703}, {754, 470}});
    m.hall({{538, 703}, {410, 831}});

    // The pairs by H&M, dining, and Tip Top. The centre court has a stair.
    m.gallery({204, 384}, {168, 384}, 1.85f, Gallery::PAIR);
    m.gallery({736, 462}, {762, 436}, 1.85f, Gallery::PAIR);
    m.gallery({587, 692}, {551, 692}, 1.85f, Gallery::PAIR);
    m.gallery({544, 501}, {544, 536}, 2.65f, Gallery::STEPS);
    for (int x : {337, 401, 467, 590, 655}) m.gallery({float(x), 488}, {float(x + 41), 488}, 3.15f);
    m.gallery({538, 557}, {538, 621}, 2.85f);
    m.gallery({625, 703}, {687, 703}, 3.1f);
    m.gallery({753, 532}, {753, 632}, 2.8f);

    // The former Sears wing. The high entrance runs behind the fashion anchor.
    m.row({204, 360}, {255, 309}, 22, {{'R', "SPRINGBANK GRILL HOUSE"}});
    m.row({255, 309}, {337, 391}, 39, {{'C', "RICHMOND WOMAN"}});
    m.row({270, 458}, {337, 391}, 55, {{'C', "RICHMOND WOMAN"}});
    m.row({263, 463}, {208, 408}, {230, 496}, {208, 452}, {{'C', "CARLING OUTFITTERS"}});
    m.row({208, 408}, {131, 408}, 44, {{'C', "CARLING OUTFITTERS"}});
    m.row({320, 459}, {453, 459}, {402, 377}, {453, 377}, {{'C', "RICHMOND WOMAN"}});
    m.row({453, 459}, {693, 459}, 40,
          {{'C', "SOUTHWEST OUTFITTERS", 2}, {'C', "OLD NORTH APPAREL"}, {'Y', "RIVER TEA CO."}, {'N', "SPRINGBANK BEAUTY"},
           {'N', "OLD NORTH SKIN CARE"}, {'J', "THAMES TIME"}, {'J', "ARVA GOLD & SILVER"}, {'J', "FORKS JEWELLERS"}});
    m.row({502, 518}, {285, 518}, 49,
          {{'H', "KENSINGTON FOOTWEAR", 2}, {'N', "BLACK SQUIRREL BEAUTY"}, {'Y', "TALBOT SWEETS"},
           {'C', "RIVER DENIM"}, {'O', "WOODFIELD OPTICAL"}, {'C', "NORTH LONDON WOMAN", 2}});
    m.row({726, 518}, {575, 518}, 45,
          {{'C', "RED MAPLE APPAREL"}, {'C', "TALBOT OUTFITTERS"}, {'C', "NORTH BRANCH BOUTIQUE"}, {'H', "OLD COURTHOUSE FOOTWEAR"}});
    m.row({575, 563}, {575, 606}, 38, {{'C', "TALBOT COLLECTION"}});
    m.row({726, 675}, {726, 563}, 36,
          {{'C', "WHARNCLIFFE THREADS", 3}, {'C', "WOODFIELD CURVE", 2}, {'C', "TALBOT LEATHER", 2}});
    m.row({575, 674}, {690, 674}, 68, {{'C', "RIVERSIDE WOMAN"}, {'N', "WOODFIELD BEAUTY", 2}});
    m.row({791, 480}, {791, 691}, 55,
          {{'C', "WHARNCLIFFE THREADS", 2}, {'C', "WESTERN LEATHER"}, {'O', "WORTLEY EYEWEAR"}, {'C', "RIVERSIDE BASICS"},
           {'N', "BLACK SQUIRREL HAIR CO."}, {'C', "MEDWAY CLOTHING CO.", 3}});
    m.row({794, 733}, {533, 733}, 86, {{'C', "BUFF BRICK THREADS", 3}, {'C', "NORTH BRANCH INTIMATES"}, {'E', "519 COMPUTERS", 2}, {'C', "MEDWAY THREADS", 3}});
    m.checkouts();
    return m;
  }();
  return plan;
}

const Mall &Mall::mason() {
  static const Mall plan = [] {
    Mall m(15344, "MASONVILLE PLACE", {-2368, -4695}, {625, 470}, .309375f, -66.7f, 9.7f, 5.9f);
    m.above = &masonUpper();
    m.doors = {{{1029, 610}, 8, "MASONVILLE PLACE  3"}, {{846, 803}, 9, "MASONVILLE PLACE  4"},
               {{530, 864}, 9, "MASONVILLE PLACE  5"}, {{158, 262}, 7, "MASONVILLE PLACE  6"}};
    m.court = {804, 393}, m.desk = {706, 484}, m.square = {538, 493};
    m.hall({{158, 262}, {196, 383}, {301, 488}, {708, 488}, {813, 383}});
    m.hall({{538, 488}, {538, 703}, {732, 703}, {843, 592}, {742, 491}});
    m.hall({{540, 703}, {453, 790}});
    m.hall({{732, 703}, {840, 811}});
    m.hall({{845, 592}, {1029, 610}});
    m.galleries = m.above->galleries;

    m.row({191, 347}, {308, 464}, {217, 321}, {308, 412}, {{'E', "519 AUTO SALES", 2}, {'C', "DORCHESTER CLOTHING CO."},
          {'C', "TALBOT UNDERGROUND"}, {'H', "BLACK SQUIRREL SHOES"}, {'H', "RED MAPLE FOOTWEAR"}});
    m.row({308, 464}, {690, 464}, 47, {{'C', "THAMES SPORT", 2.6f}, {'C', "BYRON CLOTHING CO.", 2},
          {'E', "TALBOT MOBILE"}, {'N', "TWO RIVERS SKIN & NAILS", 1.8f}, {'C', "BYRON THREADS", 1.4f},
          {'H', "GIBBONS FOOTWEAR"}, {'C', "OLD COURTHOUSE APPAREL", 2}, {'C', "GREENWAY ATHLETICS", 2}});
    m.row({512, 511}, {280, 511}, 50, {{'C', "FANSHAWE BASICS", 3}, {'N', "BUFF BRICK HAIR CO."},
          {'G', "NORTH ARCADE"}, {'C', "ARVA OUTFITTERS", 2}, {'E', "519 PHONE CO."}});
    m.row({274, 500}, {204, 430}, 57, {{'N', "BUFF BRICK TATTOO"}, {'C', "THE FORKS OUTDOORS", 3}});
    m.row({512, 677}, {512, 561}, 45, {{'C', "THAMES CLASSICS"}, {'C', "KENSINGTON APPAREL"}, {'N', "SPRINGBANK SKIN & NAILS"}});
    m.row({735, 511}, {565, 511}, 46, {{'C', "MAITLAND INTIMATES"}, {'Y', "ARVA BEAN CO."}, {'G', "FORKS FINDS"}, {'C', "KILWORTH APPAREL", 2}, {'J', "BYRON JEWELLERS"}});
    m.row({565, 557}, {565, 675}, 43, {{'n', "Hair Effects"}, {'C', "DORCHESTER THREADS", 2}, {'J', "SPRINGBANK GOLD & SILVER"}});
    m.row({608, 677}, {726, 677}, 61, {{'H', "BANDSHELL SHOES"}, {'C', "HURON SPORTING GOODS", 2}, {'G', "OLD COURTHOUSE HOBBIES"}});
    m.row({734, 729}, {535, 729}, 85, {{'X', "COVENT PHARMACY", 3}, {'U', "MEDWAY LINEN"}, {'H', "CARLING FOOTWEAR"}, {'C', "MEDWAY THREADS", 2}});
    m.checkouts();
    return m;
  }();
  return plan;
}

// Keep the high parking lots beside the two upper doors. The land falls
// away inside the building before it reaches the lower shops.
void Mall::masonGrade(Town &t) {
  const auto &m = mason();
  vec3 u = xdir(m.X, {1, 0, 0}), v = xdir(m.X, {0, 0, 1});
  for (int j = std::max(0, int((-4890 - t.z0) / Town::G)); j < t.nz * 16 && t.z0 + j * Town::G < -4480; j++)
    for (int i = std::max(0, int((-2560 - t.x0) / Town::G)); i < t.gx && t.x0 + i * Town::G < -2150; i++) {
      vec3 q{t.x0 + i * Town::G, 0, t.z0 + j * Town::G}, d = q - m.at(m.origin);
      float x = m.origin.x + dot(d, u) / m.scale, z = m.origin.y + dot(d, v) / m.scale;
      float edge = std::min({std::max({25 - x, x - 880, 235 - z, z - 580}),
                             std::max({205 - x, x - 880, 540 - z, z - 1048, x + z - 1715}),
                             std::max({880 - x, x - 1180, 273 - z, z - 660})});
      if (edge > 122) continue;
      float high = x > 305 && x < 915 && z < 362 && q.x <= -2432 ? 1.f :
                   x > 735 && x < 930 && q.x <= -2384 && q.z <= -4784 ? 1.f : 0.f;
      int k = j * t.gx + i;
      float change = (m.base + high * m.roof) * 100 - t.hill[k];
      int amount = (int)roundf(change * sat((122 - edge) / 65));
      t.hill[k] += amount, t.deep[k] += amount;
    }
}
