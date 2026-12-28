// From pictures: The Loon, October 2026, Tourism London and the City aerial.
// North block only. The library and office bridges go beyond this public hall.
const Mall &Mall::citi() {
  static const Mall plan = [] {
    Mall m(37261, "CITI PLAZA", {303, -16}, {}, 1, -20.5f, .51f, 11.6f);
    m.footprints = {{298, -17.6f, 176, 111}, {308.5f, -11, 21, 22}};
    m.hours = Week("660-1020;480-1080;480-1080;480-1080;480-1080;480-1080;540-1080;");
    m.quiet = true;
    m.court = {2, 2}, m.desk = {-28, 0}, m.square = {32, 0};
    m.doors = {{{-83.1f, 22.5f}, 6.86f, "CLARENCE"}, {{78.4f, 22.4f}, 7.4f, "WELLINGTON"}};
    m.hall({{-83, 22.5f}, {-61, 0}, {-13, 0}, {-6, 5.8f}, {2, 3}, {17, 0}, {48, 0}, {74, 22.4f}, {78.4f, 22.4f}});
    m.lights = {{{-36, 0}, 27, 5.35f, 3.56f, 5}, {{2, 2.75f}, 11, 6.36f, 3.6f, 6},
                {{30.5f, 0}, 17.5f, 5.35f, 3.56f, 5}};
    m.vents = {{-52, -23}, {-26, -12}, {-27, 13}, {31, -12}, {32, 13}, {57, 6}};
    m.units = {{-72, -21}, {-41, 19}, {27, 22}, {63, -16}};

    // The discount store faces the length of the arcade.
    m.row({-65, 6}, {-65, -6}, 17, {{'G', "LOONIE LANE"}});
    m.wall({{-65, 6}, {-84.9f, 19.45f}});
    m.wall({{-80.9f, 25.55f}, {-78, 26}, {-58, 6}});
    auto empty = [&](vec2 a, vec2 b, int count) {
      for (int i = 0; i < count; i++)
        m.row(a + (b - a) * (float(i) / count), a + (b - a) * (float(i + 1) / count), 0, {{'V', "FOR LEASE"}});
    };
    empty({-65, -6}, {-10.6f, -6}, 6);
    empty({-37, 6}, {-58, 6}, 2);
    m.row({-27, 6}, {-37, 6}, 10, {{'N', "Salon Prespa"}});
    empty({-10, 6}, {-27, 6}, 2);

    // The bookshop is just off the passageway. Exact bay widths are estimates.
    m.wall({{-10.6f, -6}, {-6.5f, -3.6f}, {13.5f, -3.6f}, {18, -5.25f}, {18, -6}});
    m.wall({{-10, 6}, {-10, 10}, {-6, 14}});
    empty({10, 14}, {-6, 14}, 2);
    m.wall({{10, 14}, {14, 10}, {14, 6}});
    m.row({18, -6}, {29, -6}, 9, {{'G', "Friends Book Store", 1, BOOKS}});
    empty({29, -6}, {50, -6}, 2);
    empty({46, 6}, {14, 6}, 3);
    m.wall({{50, -6}, {77, 18}, {78.4f, 18}});
    m.wall({{65, 23}, {69, 27.5f}, {78.4f, 26.7f}});
    // Banking centre on the Wellington return, with an ATM facing the hall.
    m.row({65, 23}, {46, 6}, {51, 26}, {40, 16}, {{'O', "RIDOUT STREET BANK", 1, BRANCH}});
    m.machines = {{{43, 5.48f}, PI, "RIDOUT STREET BANK"}};
    m.checkouts();
    return m;
  }();
  return plan;
}
