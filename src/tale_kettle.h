// The shortest story there can be, to copy from: two chapters, a choice, and what comes of it. See llm-wiki/stories.md
namespace tale {
namespace kettle {
enum { DOREEN, ALF };
static Look doreen() {
  Look l = folk(41, true, .9f, 3, 0x7a5a78, 0x4a4440);
  return l.hairT = 9, l.glasses = 1, l.scale = .93f, l;
}
static Look alf() {
  Look l = folk(58, false, .8f, 2, 0x5a6a58, 0x4a4238);
  return l.hatT = 2, l.hat = rgb(0x35533a), l;
}
static const Story S = {
    "kettle", "DOREEN'S KETTLE", "Doreen is moving to a smaller place. One thing in the last box is not hers.",
    {
        {"DOREEN", doreen, kerb(96, -388), When().hours(9, 23), {{"Hello there. Mind the boxes."}, {"There he is! Alf rang me up. We talked for an hour.", over() && is("said")}, {"Any word from Alf? No? Well. It is only a kettle.", over() && !is("said")}}},
        {"ALF", alf, kerb(-196, -262), When().hours(9, 23.9f).if_(after("box")), {{"The kettle works. It never did before."}}},
    },
    {},
    {
        {"box", "THE LAST BOX", DOREEN, nullptr, When().hours(9, 23),
         {
             talk({{DOREEN, "You have arms. Good. This box goes to Alf, on the next street over."},
                   {YOU, "What is in it?"},
                   {DOREEN, "His kettle. I borrowed it in 1988 and then it was too late to say so."}}),
             take(kerb(102, -388), BOX, "the box", "Take the box beside Doreen"),
             give(ALF, "the box", "Bring the box to Alf. It is an old kettle, so no hurry"),
             talk({{ALF, "Is that my kettle? I bought a new one in 1988. Who had it?"}}),
             choose("What do you tell Alf?", {{"Doreen had it, and she is sorry", "said", 1}, {"It was just standing there", "said", 0}}),
             talk({{ALF, "Doreen! With the bicycle? Give me her number.", is("said")}, {ALF, "For 38 years? Huh. This town.", !is("said")}}),
         },
         {{60, 3, "Carried a box"}}, "One kettle, home again"},
        {"tea", "TEA FOR THREE", DOREEN, "It's Doreen, with the kettle. Come by when you have a minute, dear.", When().days(1).hours(14, 22),
         {
             talk({{DOREEN, "You told him! He rang. He talked about my bicycle for an hour.", is("said")},
                   {DOREEN, "He never rang. You did not say it was me? No, no. It is my own fault.", !is("said")},
                   {DOREEN, "Here. For the gas. And I made butter tarts."}}),
             pass(40, "Tea, tarts, and forty years of news"),
         },
         {{200, 4, "Tea with Doreen", -1, 0, 0, is("said")}, {80, 1, "Tea with Doreen", -1, 0, 0, !is("said")}}, "Butter tarts beat money"},
    }};
static Add add(S);  // the example of llm-wiki/stories.md, and something for the evening
}  // namespace kettle
}  // namespace tale
