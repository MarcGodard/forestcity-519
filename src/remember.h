#pragma once
// ============================================================================
//  11g. PLACES LONDONERS REMEMBER
//     Whoever comes on foot to one of the places of kit_remember.inc reads its
//     line, once each time he comes. What people nearby say goes through
//     Crowd::speak in street_life.h, the party in the pit through posts() there.
// ============================================================================
struct Remember {
  std::vector<char> in;
  void step();












};
extern  Remember remember;
