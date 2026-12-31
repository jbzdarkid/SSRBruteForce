#pragma once
#include <absl/container/flat_hash_set.h>
#include "Level3.h"

Level LachrymoseHead(5, 4, "Lachrymose Head",
  "_###_"
  "aab__"
  "__bcc"
  "^###_");

Level Southjaunt(4, 5, "Southjaunt",
  " >_ "
  "____"
  "a##b"
  "a##b"
  "____");

Level InfantsBreak(7, 4, "Infant's Break",
  "  ___  "
  "  aab  "
  "##_<b# "
  "##   ##");

Level ComelyHearth(5, 5, "Comely Hearth",
  "  ___"
  "__<_ "
  "aa#bB"
  "_##_ "
  "___  ");

Level LittleFire(4, 4, "Little Fire",
  "____"
  "aa#b"
  "_#_b"
  "_>__");

Level Eastreach(5, 5, "Eastreach",
  "a__# "
  "abb##"
  "_<_  "
  "_##  "
  " ##  ");

Level BaysNeck(4, 4, "Bay's Neck",
  "__#_"
  " _ _"
  "a#_<"
  "a__ ");

Level BurningWharf(6, 3, "Burning Wharf",
  ">_aa__"
  "_b## _"
  " B## _");

Level HappyPool(6, 6, "Happy Pool",
  " _aa__"
  "__   _"
  "_  # _"
  "_ #  _"
  "v   __"
  "_____ ");

Level MaidensWalk(4, 4, "Maiden's Walk",
  "#a_#"
  "#a__"
  " _^_"
  "__  ");

Level FieryJut(6, 4, "Fiery Jut",
  "###  _"
  "###ab_"
  "###abv"
  "###  _");

Level MerchantsElegy(5, 4, "Merchant's Elegy",
  "_____"
  "_#ab#"
  "^#ab#"
  "_____");

Level Seafinger(5, 5, "Seafinger",
  "_##A "
  "_##a_"
  "_##  "
  "   b^"
  "   b_");

Level TheClover(7, 7, "The Clover",
  " aa____"
  " ##   _"
  " ## ##b"
  ">___##b"
  " ##____"
  " ##_   "
  " cc_   ");

Level InletShore(4, 4, "Inlet Shore",
  "__a_"
  "^_a#"
  "#b__"
  "_b__");

Level TheAnchorage(10, 6, "The Anchorage",
  "   _______"
  "   _ _   _"
  " ####ABC _"
  " ####abc_^"
  "          "
  "__##      ");


Level EmersonJetty(19, 17, "Emerson Jetty",
  "         ___  _    "
  "____1__________1 1 "
  "_______1__     __  "
  "______11_1     1_  "
  "_aa__  ___      _  "
  "_____  ___      _  "
  "        _       _  "
  "        __>________"
  "            _   _1_"
  "            _1  ___"
  "            _      "
  "            _      "
  "           1__     "
  "             _     "
  "           ____    "
  "          ##_1_    "
  "          ##___    ");

Level SadFarm(11, 9, "Sad Farm",
  "   11111   "
  "___1___1   "
  "___1___1   "
  "___1_1_1   "
  "_a___1_1   "
  "_a___1_1111"
  "___1_____##"
  "___1_____##"
  "^__1111    ");

Level Cove(8, 6, "Cove",
  "__1__#v_"
  "_____#__"
  "________"
  "   __ab_"
  "    _ab_"
  "    ____");

Level GreatTowerImanex(14, 11, "2-4 Great Tower (after imanex's start) (with no stacked sausages)",
  "       #  #   "
  "     1##1##   "
  "  1111 11 1   "
  "  1_______U___"
  "  1___________"
  "##1___________"
  " # _______ab__"
  " 11_____ccab__"
  "##1___>__dd___"
  " # ___________"
  " 11L__________");


Level TheGreatTower = [] {
  Level theGreatTower(19, 19, "The Great Tower",
    "         $  $      "
    "        $$ $$      "
    "         #  #      "
    "       1##1##      "
    "    1111 11 1      "
    "    1_______U______"
    "    1______________"
    "$$##1______________"
    " $ # ______________"
    "   11______________"
    "$$##1______ab______"
    " $ # ______ab______"
    "   11L______>______"
    "     ______________"
    "     ______________"
    "     ______________"
    "     ______________"
    "     ______________"
    "     ______________",
    {},
    {},
    {Sausage{11, 10, 12, 10, 1}, Sausage{11, 10, 11, 11, 2}, Sausage{11, 10, 12, 10, 3}, Sausage{12, 10, 12, 11, 2}, Sausage{11, 11, 12, 11, 1}, Sausage{11, 11, 12, 11, 3}});
  theGreatTower.heuristic = [](const Level* level, u32 depth) {
    // This level has *many* sausages, so we need quite a few heuristics to prevent a state explosion.
    const Stephen& stephen = level->GetStephen();
    if (!stephen.HasFork()) return false; // We cannot drop the fork in this level.

    u8 groundedVertical = 0;
    u8 groundedHorizontal = 0;
    u8 nearestUncookedSausage = 0xFF;
    u8 partiallyCooked = 0;
    u8 fullyCooked = 0;
    u32 grillDist = 0;
    u32 ladderDist = 0;

    // Track the first grounded sausage we find of each orientation, since only one sausage can fit in each grill slot.
    s8 firstHorizontalY = -1;
    s8 firstVerticalX = -1;

    constexpr u32 DROP_SAUSAGES = 25;
    constexpr u32 SLOT_SAUSAGES = 40;
    constexpr u32 COOK_SAUSAGES = 140;

    for (const Sausage& sausage : level->GetSausages()) {
      if (depth < DROP_SAUSAGES) {
        if (sausage.IsAt(stephen.forkX, stephen.forkY, stephen.forkZ)) return false; // We cannot unspear in this level.
        if (sausage.IsAt(stephen.x, stephen.y, stephen.z + 1)
          && sausage.IsAt(stephen.forkX, stephen.forkY, stephen.forkZ + 1)) return false; // We cannot unseat an aligned head-hat in this level.

        if (sausage.z == 0) {
          if (sausage.IsParallelTo(Direction::Left)) { groundedHorizontal++; } else { groundedVertical++; }
          int distance = std::abs(sausage.x1 - stephen.x) + std::abs(sausage.y1 - stephen.y);
          if (distance < nearestUncookedSausage) nearestUncookedSausage = (u8)distance;
        }

      } else if (depth < SLOT_SAUSAGES) {
        if (sausage.z >= 2) return false; // We expect all towers to be fully unstacked by this point.
        if (sausage.z == 0) {
          if (sausage.IsParallelTo(Direction::Left)) { groundedHorizontal++; } else { groundedVertical++; }

          // Once the sausages are dropped, they must stay within the lanes of the grills. (disabled for now, I think grillDist covers this)
          if (sausage.x1 == sausage.x2) {
            if (sausage.x1 < 8 || sausage.x2 > 13) return false;
          } else {
            if (sausage.y1 < 8 || sausage.y2 > 13) return false;
          }

          if (sausage.IsParallelTo(Direction::Left)) {
            grillDist += std::abs(sausage.x1 - 2); // travel to the west grills (x=2)
            if (firstHorizontalY == -1) {
              firstHorizontalY = sausage.y1; // defer the lane cost until we know whether a second sausage shares the lanes
            } else {
              // Best case, the lower of the pair takes y=8 and the higher takes y=11.
              grillDist += std::abs(std::min(firstHorizontalY, sausage.y1) - 8);
              grillDist += std::abs(std::max(firstHorizontalY, sausage.y1) - 11);
            }
          } else {
            grillDist += std::abs(sausage.y1 - 2); // travel to the north grills (y=2)
            if (firstVerticalX == -1) {
              firstVerticalX = sausage.x1;
            } else {
              grillDist += std::abs(std::min(firstVerticalX, sausage.x1) - 8);
              grillDist += std::abs(std::max(firstVerticalX, sausage.x1) - 11);
            }
          }

          if (__popcnt(sausage.flags) == 2) {
            partiallyCooked++;
          } else {
            int distance = std::abs(sausage.x1 - stephen.x) + std::abs(sausage.y1 - stephen.y);
            if (distance < nearestUncookedSausage) nearestUncookedSausage = (u8)distance;
          }
        }

        // Once the sausages are dropped, they should be supported parallel -- there is no way to rotate them safely, unless they're on stephen's head.
        if (sausage.z == 1 && !sausage.IsAt(stephen.x, stephen.y, stephen.z + 1)) {
          bool hasParallelSupport = false;
          bool hasPerpendicularSupport = false;
          for (const Sausage& otherSausage : level->GetSausages()) {
            if (otherSausage.z != 0) continue;
            if (otherSausage.IsAt(sausage.x1, sausage.y1, 0) || otherSausage.IsAt(sausage.x2, sausage.y2, 0)) {
              bool parallel = sausage.IsParallelTo(Direction::Left) == otherSausage.IsParallelTo(Direction::Left);
              hasParallelSupport |= parallel;
              hasPerpendicularSupport |= !parallel;
            }
          }
          if (hasPerpendicularSupport && !hasParallelSupport) return false;
        }

      } else if (depth < COOK_SAUSAGES) {
        if (sausage.z >= 2) return false; // We expect all towers to be fully unstacked by this point.
        if (sausage.z == 0) {
          if (sausage.IsParallelTo(Direction::Left)) groundedHorizontal++; else groundedVertical++;

          // Once the sausages are dropped, they must stay within the lanes of the grills.
          if (sausage.x1 == sausage.x2) {
            if (sausage.x1 < 8 || sausage.x2 > 13) return false;
          } else {
            if (sausage.y1 < 8 || sausage.y2 > 13) return false;
          }

          if (sausage.IsParallelTo(Direction::Left)) {
            grillDist += std::abs(sausage.x1 - 2); // travel to the west grills (x=2)
            if (firstHorizontalY == -1) {
              firstHorizontalY = sausage.y1; // defer the lane cost until we know whether a second sausage shares the lanes
            } else {
              // Best case, the lower of the pair takes y=8 and the higher takes y=11.
              grillDist += std::abs(std::min(firstHorizontalY, sausage.y1) - 8);
              grillDist += std::abs(std::max(firstHorizontalY, sausage.y1) - 11);
            }
          } else {
            grillDist += std::abs(sausage.y1 - 2); // travel to the north grills (y=2)
            if (firstVerticalX == -1) {
              firstVerticalX = sausage.x1;
            } else {
              grillDist += std::abs(std::min(firstVerticalX, sausage.x1) - 8);
              grillDist += std::abs(std::max(firstVerticalX, sausage.x1) - 11);
            }
          }
        }

        if (__popcnt(sausage.flags) == 2) partiallyCooked++;
        else if (sausage.IsFullyCooked()) fullyCooked++;
        else {
          int distance = std::abs(sausage.x1 - stephen.x) + std::abs(sausage.y1 - stephen.y);
          if (distance < nearestUncookedSausage) nearestUncookedSausage = (u8)distance;
        }
      } else {
        if (sausage.IsFullyCooked()) fullyCooked++;
      }
    }

    // There is no way to re-stack or re-orient dropped sausages, and the grills need exactly 2 of each orientation.
    if (groundedHorizontal > 2 || groundedVertical > 2) return false;

    if (depth < SLOT_SAUSAGES && partiallyCooked < 4 && nearestUncookedSausage > 7) return false; // Stephen must stay near the sausages during the drop and slot phases.

    // The slot budget must also cover Stephen's travel back to the west ladder (at 5, 12).
    if (stephen.z == 0) {
      ladderDist = std::abs(stephen.x - 5) + std::abs(stephen.y - 12);
    } else {
      ladderDist = 0;
    }
    if (depth < 88 && depth + grillDist + ladderDist > 88) return false; // During the slot phase, sausages need to steadily move into place.

    if (depth >= COOK_SAUSAGES && stephen.z == 0 && fullyCooked != 8) return false; // Stephen may not climb down the ladder until all 8 sausages are done.

    /* IW(2) novelty check. Not stable but helped to find some heuristics.
    if (depth >= DROP_SAUSAGES && depth < SLOT_SAUSAGES && stephen.z == 0) {
      struct Atom {
        u32 index : 4, x : 5, y : 5, z : 3, flags : 6, pad : 9;
        Atom() = default;
        Atom(u32 i, const Sausage& g)
          : index(i), x(g.x1), y(g.y1), z(g.z), flags((g.flags & 0x1F) | ((u32)(g.x1 != g.x2) << 5)), pad(0) {}
        Atom(const Stephen& s)
          : index(15), x(s.x), y(s.y), z(s.z), flags((u32)s.dir), pad(0) {}
        u64 bits() const { return *(u32*)this; }
      };
      static absl::flat_hash_set<u64> seen;

      Atom atoms[NUM_SAUSAGES + 1];
      atoms[0] = Atom(stephen);
      u32 i = 1;
      for (const Sausage& sausage : level->GetSausages()) {
        atoms[i] = Atom(i, sausage);
        i++;
      }

      bool novel = false;
      for (int i = 0; i < NUM_SAUSAGES + 1; i++) {
        for (int j = 0; j < i; j++) {
          u64 key = (atoms[i].bits() << 32) | atoms[j].bits();
          novel |= seen.insert(key).second;
        }
      }
      if (!novel) return false;
    }
    //*/

    return true;
  };

  return theGreatTower;
}();

Level ThePaddock(10, 6, "The Paddock",
  " 11____111"
  "1_#_aa_# 1"
  "1_#_bb_# 1"
  "111__v_111"
  " ________ "
  " ________ ");

Level BeautifulHorizon(8, 5, "Beautiful Horizon",
  "   ____#"
  "  1__1_#"
  " ab____#"
  "1ab__>_#"
  "  1     ");

Level BarrowSet(18, 6, "Barrow Set",
  "   ___            "
  "   ___1___________"
  "_________111_aa___"
  "_##__>__1111_bb_1_"
  "_##_____ __ ______"
  "________1111______");

Level RoughField(9, 5, "Rough Field",
  "________ "
  "__>_____ "
  "____1_111"
  "_ab____#1"
  "_ab____#1");

Level FallowEarth(7, 4, "Fallow Earth",
  "_a#11__"
  "_A#_1__"
  "___>___"
  "  ___  ");

Level TwistyFarm(10, 14, "Twisty Farm",
  "       11 "
  "      1_##"
  "     1__##"
  "    1____ "
  "1_____  # "
  "1____   ##"
  "1__       "
  " 1__      "
  "  1__     "
  "   1_____ "
  "  >__a  _ "
  "  ___a 1_ "
  "  _bb_  _ "
  "     ____ ");

Level ColdJag(12, 5, "3-1 Cold Jag",
  "    222_3__1"
  "    1_ab____"
  "    1_ab____"
  "__##U_____11"
  "__##_>______",
  {},
  {},
  {Sausage{11, 0, 11, 1, 1}});

Level ColdFinger = [] {
  Level coldFinger(17, 6, "3-2 Cold Finger",
    "____________     "
    "____________     "
    "3?_a___^____1    "
    "___a______1__    "
    "__________1__##__"
    "         __ _##__",
    {},
    {},
    {Sausage{3, 2, 3, 3, 1}, Sausage{3, 2, 3, 3, 2}},
    {SpecialTile({0, 3})});

  coldFinger.heuristic = [](const Level* level, u32 depth) {
    for (const Sausage& sausage : level->GetSausages()) {
      // ColdFinger requires all sausages to be vertical to win, and we can't rotate sausages once they drop to the ground.
      // If any sausage reaches the ground and is facing horizontal, the level is lost.
      if (sausage.z == 0 && sausage.IsParallelTo(Direction::Left)) return false;
    }
    return true;
  };

  return coldFinger;
}();

Level ColdEscarpment(14, 16, "3-3 Cold Escarpment",
  "________      "
  "________      "
  "_______D      "
  "__aa__222     "
  "______232_____"
  "______222_____"
  "______ _______"
  "__b___ _______"
  "__b___222L_222"
  "______232  222"
  "______222__222"
  "___^     ___U_"
  "____    1L____"
  "___R1####_____"
  "     ####     "
  "      11      ");

Level ColdTrail = [] {
  Level coldTrail(19, 10, "3-4 Cold Trail",
  "11111_______       "
  "11111_______       "
  "11111_______       "
  "11111________R1111 "
  "11111L_______ ## # "
  "11111___>___ _##_##"
  "____________       "
  "____________       "
  "_____________      "
  "______________     ",
  {},
  {},
  {Sausage{1, 2, 2, 2, 1}, Sausage{1, 3, 1, 4, 1}, Sausage{2, 3, 2, 4, 1}});
  coldTrail.heuristic = [](const Level* level, u32) {
    // In the optimal solution, Stephen (and the sausages) never enter the lower half of the puzzle. Sausages are
    // normalized so (x1,y1) is the upper/left half, hence y2 >= y1 -- testing the lower end's y2 alone bounds both.
    const Stephen& stephen = level->GetStephen();
    if (stephen.y > 5) return false;
    for (const Sausage& sausage : level->GetSausages()) {
      if (sausage.y2 > 5) return false;
    }
    return true;
  };
  return coldTrail;
}();

Level ColdCliff(8, 8, "3-5 Cold Cliff",
  "2222    "
  "2222    "
  "2222    "
  "2222    "
  "2222__  "
  "_U__####"
  "____####"
  "     111",
  Stephen{2, 4, 2, Right},
  {Ladder{4, 4, 1, Left}},
  {Sausage{1, 1, 2, 1, 2},
  Sausage{1, 2, 1, 3, 2},
  Sausage{2, 2, 2, 3, 2}});

Level ColdPit(10, 10, "3-6 Cold Pit",
  "  11111111"
  "  11111111"
  "  11111111"
  "  111__111"
  "1_111__111"
  "1    ##   "
  "1    ##   "
  "11$$1__   "
  "1 $$111   "
  "11111     ",
  Stephen{4, 4, 1, Down},
  {Ladder{8, 0, 1, Up}}, // Extra ladder somehow included in the level, not actually useful
  {Sausage{8, 2, 9, 2, 1},
  Sausage{3, 3, 3, 4, 1}});

Level ColdPlateau(10, 10, "3-7 Cold Plateau",
  "1111111111"
  "1111111111"
  "1111111111"
  "1222111111"
  "1232111111"
  "1222111111"
  "1111111111"
  "1111111111"
  "   _$$    "
  "   _$$    ",
  Stephen{3, 7, 1, Right},
  {Ladder{2, 6, 1, Up}},
  {Sausage{5, 3, 6, 3, 1},
  Sausage{8, 3, 8, 4, 1}});

Level ColdHead(12, 12, "3-8 Cold Head",
  "        1$$1"
  "        1111"
  "        1211"
  "        1111"
  "        1111"
  "     11____ "
  "     11____ "
  "     __1111 "
  "11111__1111 "
  "1$$11__1111 "
  "1$$11_R1111 "
  "11111       ",
  Stephen{9, 9, 1, Down},
  {},
  {Sausage{7, 8, 7, 9, 1}, Sausage{8, 7, 9, 7, 1}});

Level ColdLadder(13, 8, "3-9 Cold Ladder",
  "__1111111    "
  "__1111111    "
  "__1111111    "
  "____aa___    "
  "____bc___##__"
  "____bc___##__"
  "__________   "
  "__________   ",
  Stephen{4, 2, 1, Right},
  {Ladder{4, 3, 0, Up}});

Level ColdSausage(13, 5, "3-10 Cold Sausage",
  "       111111"
  "###### 111111"
  "######1111111"
  "###### 111111"
  "       111111",
  Stephen{11, 4, 1, Left},
  {},
  {Sausage{8, 1, 9, 1, 1}, Sausage{10, 1, 11, 1, 1},
  Sausage{8, 2, 9, 2, 1},
  Sausage{8, 3, 9, 3, 1}, Sausage{10, 3, 11, 3, 1}});

Level ColdTerrace(10, 10, "3-11 Cold Terrace",
  "22211__222"
  "____U_____"
  "__1_______"
  "__Uaa_1___"
  "__________"
  "___<______"
  "     ##   "
  "     ##   "
  "     __   "
  "     __   ",
  {},
  {Ladder{2, 1, 1, Up}, Ladder{7, 1, 1, Up}},
  {Sausage{0, 0, 1, 0, 2}, Sausage{8, 0, 9, 0, 2}});

Level ColdHorizon(15, 5, "3-12 Cold Horizon",
  "222222______111"
  "2  222______111"
  "2  222______111"
  "2##___ _ _ __#_"
  "2##____ _ _ _##",
  Stephen{3, 2, 2, Up},
  {Ladder{1, 4, 1, Left}, Ladder{1, 4, 0, Left}},
  {Sausage{4, 0, 5, 0, 2}, Sausage{4, 1, 4, 2, 2}});


Level ColdGate = [] {
  Level coldGate(18, 11, "3-13 Cold Gate",
  "#####             "
  "####?22277        "
  "####?21$$1        "
  "####?21$$1  ______"
  " 1    117_##______"
  " 1    11 _##______"
  " 1         1L___^_"
  "21          ______"
  " 1          ______"
  " U1         _     "
  " ____________     ",
  {},
  {Ladder{9, 2, 1, Up}, Ladder{9, 2, 2, Up}, Ladder{9, 2, 3, Up}, Ladder{9, 2, 4, Up}, Ladder{9, 2, 5, Up}, Ladder{9, 2, 6, Up}, Ladder{7, 4, 1, Right}},
  {Sausage{14, 5, 14, 6, 0},  // tower sausage 0, z=0
  Sausage{14, 5, 14, 6, 1},  // tower sausage 1, z=1
  Sausage{14, 5, 14, 6, 2},  // tower sausage 2, z=2
  Sausage{14, 5, 14, 6, 3},  // tower sausage 3, z=3
  Sausage{14, 5, 14, 6, 4},  // tower sausage 4, z=4
  Sausage{14, 5, 14, 6, 5},  // tower sausage 5, z=5
  Sausage{14, 5, 14, 6, 6}}, // tower sausage 6, z=6
  {SpecialTile({0, 2}, {0}), SpecialTile({0, 2}, {0}), SpecialTile({0, 2}, {0})});
  coldGate.heuristic = [](const Level* level, u32 depth) {
    // This level has 7 sausages, which means there's a fairly massive state explosion around depth 70.
    // Mostly, these states are exploring the right side -- which has a limited number of grills.
    // We can get out ahead of this because we know that the optimal solution is 84 moves,
    // so we can eliminate unwinnable states where many sausages are uncooked in the right side.
    if (depth < 66) return true;
    u8 uncooked = 0;
    for (const Sausage& sausage : level->GetSausages()) {
      if (sausage.x2 >= 12 && !sausage.IsFullyCooked()) uncooked++;
    }
    return uncooked < 3;
  };
  return coldGate;
}();

Level ColdFrustration(10, 9, "3-14 Cold Frustration",
  "2  _____  "
  "111L_D__  "
  "1    222  "
  "U_1_#_U___"
  "_a_ #___1_"
  "_a1_#_____"
  "_b__22____"
  "^b_R22____"
  "____22____",
  {},
  {},
  {Sausage{4, 8, 5, 8, 2}});

Level WretchsRetreat(11, 8, "4-1 Wretch's Retreat",
  "     1     "
  "     #     "
  "_______111_"
  "____a__121_"
  "____a__111_"
  "__1_____U__"
  "____bb_>___"
  "___________");

Level ToadsFolly = [] {
  Level toadsFolly(10, 10, "4-2 Toad's Folly",
  "__________"
  "_##_______"
  "_##_____2_"
  "__________"
  "222L______"
  "252L_^_aa_"
  "222_______"
  "__________"
  "________1_"
  " _________",
  {},
  {},
  {Sausage{7, 2, 8, 2, 2}, Sausage{7, 8, 8, 8, 1}});
  toadsFolly.heuristic = [](const Level* level, u32 depth) {
    // This level has 3 sausages, one of which is on a 2-high pillar.
    // To beat the level, you must knock it off the pillar and cook it.
    // The fastest any path does this is move 84,
    // so we allocate +10 moves in case there's a more efficient setup for the other sausages.
    if (depth < 94) return true; // move-84 clear + 10-move buffer
    for (const Sausage& sausage : level->GetSausages()) {
      if (sausage.IsAt(8, 2, 2)) return false;
    }

    // Sadly, the above is not sufficient to constrain the search space (although it does a good job).
    // We compute a bare count of "distances the sausages have to travel" plus "distance stephen has to travel" (as manhattan distances).
    // This is not perfectly accurate, it provides a safe upper bound requirement for a solution to win by move 145 (best is 142).
    const int limit = 143 - (int)depth;
    const Stephen& stephen = level->GetStephen();
    for (const Sausage& s : level->GetSausages()) {
      if (s.IsFullyCooked()) continue;
      if (s.x1 + s.y1 > limit || stephen.x + stephen.y > limit) return false;
    }
    return true;
  };
  return toadsFolly;
}();

Level SludgeCoast(10, 11, "4-3 Sludge Coast",
  "11111_____"
  "11111_____"
  "11222?____"
  "11111_____"
  "11111_____"
  "11aU______"
  "__a_______"
  "_____bb___"
  "    ##    "
  "    ##    "
  "    __    ",
  Stephen{3, 5, 0, Right},
  {},
  {},
  {SpecialTile({0, 2})});

Level FoulFen(9, 9, "4-4 Foul Fen",
  "122211111"
  "123211111"
  "122211131"
  "111111111"
  "111111111"
  "_____1111"
  "_____#___"
  "__##_11__"
  "_____U___",
  Stephen{3, 4, 1, Left},
  {Ladder{2, 3, 1, Up}, Ladder{3, 3, 1, Up}},
  {Sausage{5, 3, 5, 4, 1}});

Level CrunchyLeaves(8, 10, "4-5 Crunchy Leaves",
  "     111"
  "     121"
  " 222 111"
  " 232##__"
  " 222##  "
  "_U__  R1"
  "_aa_  _1"
  "___v_b_U"
  "_1___b__"
  "______  ",
  {},
  {Ladder{2, 4, 2, Up}},
  {Sausage{7, 1, 7, 2, 1}});

Level GatorPaddock(12, 10, "4-6 Gator Paddock",
  "____11111211"
  "____1____?#1"
  "_aa______##1"
  "____1____##1"
  "____11111111"
  "____________"
  "______12____"
  "_____R12____"
  "______R1____"
  "____________",
  Stephen{5, 7, 0, Down},
  {Ladder{6, 6, 1, Right}, Ladder{7, 8, 1, Up}},
  {},
  {SpecialTile({0, 2}, {0})});

Level TheGorge(20, 11, "5-1 The Gorge",
  "            ________"
  "            ________"
  "            ________"
  "            _1R1_31_"
  "333533?33332_1____1_"
  "333333433332_1______"
  "333334433311________"
  "3333344333111_______"
  "  __##_U___1_______ "
  "  __##__1_____1____ "
  "       ____         ",
  Stephen{3, 6, 3, Up},
  {},
  {Sausage{1, 6, 2, 6, 3}, Sausage{11, 4, 11, 5, 2}, Sausage{13, 4, 13, 5, 1}},
  {SpecialTile({0, 3})});

Level WidowsFinger(16, 11, "5-2 Widow's Finger",
  "             223"
  "             2?2"
  "             232"
  "         222R222"
  "     ##  232_222"
  "     ##  222_222"
  "_## _____U__ _22"
  "_##_ __^_____   "
  " 1  1L__aa_b_   "
  " 1111_1____b_   "
  "     ________   ",
  {},
  {Ladder{10, 5, 2, Up}, Ladder{13, 6, 1, Up}},
  {Sausage{13, 1, 13, 2, 2}},
  {SpecialTile({0, 2})});

Level Skeleton(25, 11, "5-3 Skeleton",
  "          _______________"
  "          _______________"
  "          _______________"
  "          __111_______3__"
  "1111  _   __121__abc__U__"
  "1 _#__ 111L_111__abc_____"
  "1 _#   2  __111__________"
  "U_#____? ____U___________"
  "_____?___ _______________"
  "___112    __^____________"
  "___U__    _____ _________",
  {},
  {},
  {},
  {SpecialTile({0, 2}), SpecialTile({0, 2})});

Level SlopeView(18, 8, "5-4 Slope View",
  "        $$     1  "
  "   __   $$___aa_1 "
  "??22222211__R11_  "
  "2222322211______  "
  "2222222211___bb_##"
  "2222222211L_____##"
  "           ##     "
  "           ##     ",
  Stephen{4, 5, 2, Left},
  {Ladder{4, 4, 2, Up}, Ladder{8, 5, 1, Left}},
  {Sausage{6, 3, 6, 4, 2}},
  {SpecialTile({0, 2}), SpecialTile({0, 2})});

Level LandsEnd(13, 7, "5-5 Land's End",
  "      R1     "
  "R1___ __  3  "
  "____ __R223__"
  "_____ __223__"
  "____ ________"
  "   ##________"
  "   ##________",
  Stephen{10, 2, 3, Left},
  {Ladder{9, 3, 2, Right}},
  {Sausage{9, 2, 9, 3, 2}});

// WARNING: ladder cell (6,4) faces [Left/Up]; kept Left (the C++ _ladders array stores one dir per cell)
Level Crater(13, 7, "5-6 Crater",
  "2222222  1 # "
  "2     2____#_"
  "2     2L_1_1#"
  "2    22____1_"
  "232%%2U_a____"
  "   %% __a___^"
  "         _   ",
  {},
  {Ladder{0, 4, 2, Right}, Ladder{6, 4, 1, Left}},
  {Sausage{2, 4, 2, 5, 2}});

Level PressurePoints(18, 13, "5-7 Pressure Points",
  "     _____        "
  "  222_____1       "
  "  232_____1a____  "
  "  222__1__1a____##"
  "  _U___U____1_1_##"
  "  __________ ___  "
  "  ________b_ 1 _  "
  "##___?2___b_ _ _  "
  "##______^___ ___  "
  "  __________1_1   "
  "  ____________    "
  "           _1_1   "
  "           ___    ",
  {},
  {Ladder{3, 3, 2, Up}},
  {},
  {SpecialTile({0, 2})});

Level OpenBaths(17, 19, "5-8 Open Baths",
  "         2       "
  "         11111   "
  "         1   U   "
  "         U   _   "
  "         _   _## "
  "         _   _ # "
  "         _   _   "
  "         _   _   "
  "         _   _   "
  "  ________112?2  "
  "  _______1_____a_"
  "  _________1___a_"
  "  ____2?____ ____"
  "  32_11_____     "
  "  32_11_____     "
  "##U__U______     "
  "##__________     "
  "       ##        "
  "       ##        ",
  Stephen{2, 13, 3, Right},
  {},
  {Sausage{3, 13, 3, 14, 2}, Sausage{5, 13, 6, 13, 1}},
  {SpecialTile({0, 2}), SpecialTile({0, 2})});

Level Drumlin(13, 7, "5-9 Drumlin",
  "  111        "
  "  1111111    "
  "22211a_b1    "
  "232_1acb1    "
  "222_U_c_1    "
  "_U_______##__"
  "____>____##  ",
  {},
  {Ladder{1, 4, 2, Up}});

Level TarryRidge(16, 7, "5-10 Tarry Ridge",
  "       1111111  "
  "   ____U___2U2  "
  "222_a__111____  "
  "232_a__U______##"
  "222______>____##"
  "_U_________ ##  "
  "            ##  ",
  {},
  {Ladder{1, 4, 2, Up}},
  {Sausage{10, 0, 11, 0, 1}});

Level RoughView(11, 13, "5-11 Rough View",
  "    ##     "
  " R33##     "
  " _22__  1L_"
  "_______##_a"
  "__21___##_a"
  "___U__  1_1"
  "  1_______1"
  " 1___^  1_1"
  "  _1#1____1"
  "  ___#__1_1"
  "   __1__ _ "
  "   1____ _ "
  "    1___   ",
  {},
  {Ladder{3, 4, 1, Left}},
  {Sausage{2, 2, 3, 2, 2}});

Level BabyRock(14, 10, "5-12 Baby Rock",
  "           111"
  " __222__ __121"
  " _R232__ ##111"
  " __232__ ##   "
  " __232__ _    "
  " __222__  _   "
  "___________1  "
  "_2_aa_v_2111  "
  "_1_bb__R1122  "
  "_U______ 1    ",
  {},
  {Ladder{3, 2, 2, Right}, Ladder{1, 8, 1, Up}});

Level FolkloreSetup(8, 9, "6-2.5 Folklore Setup",
  "________"
  "41_1____"
  "41_1_1__"
  "4111112 "
  "41_1_11 "
  "41_1_11 "
  "4111111 "
  "5444451 "
  "        ",
  Stephen{1,1,1,Down},
  {},
  {Sausage{3,1,3,2,1}, Sausage{1,6,2,6,1}, Sausage{4,6,5,6,1}});

Level TheSplittingBough1(16, 6, "6-5 The Splitting Bough (Part 1/2)",
  "_______1________"
  "__aa_________##_"
  "_______111_1_##_"
  "____<__1________"
  "___________     "
  "________        ");

Level SuspensionBridgeSetup(30, 14, "6-10.5 Suspension Bridge Setup",
  "___ _ _     _ _1_____________4"
  "________ _ _ _ 1___11____1___4"
  "1______ _ _ _ _____11________4"
  "________ ___ _ ___aa__55____54"
  "_______ _ ___ __1_bb_________4"
  "___1___________<___________114"
  "_________11_________11_____114"
  "______________     _______    "
  "       ______       ______    "
  "       _________ _________    "
  "       _______1_ _1_______    "
  "       _________ _________    "
  "       __11__ 1   1 ______    "
  "       ______                 ");

Level CuriousDragonsSetup(13, 14, "6-11.5 Curious Dragons Setup",
  "__1___444___1"
  "______444___1"
  "5____5444__44"
  "______444__44"
  "<___aa444__44"
  "____bb444__44"
  "    ________ "
  "    ________ "
  "    ____     "
  "    ____     "
  "    _1__     "
  "    _1__     "
  "    ____     "
  "    ____     ");

Level CuriousDragons2(11, 9, "6-11 Curious Dragons (Part 2/2)",
  "    _______"
  "    11___1_"
  "_aBb_____U_"
  "_acC_______"
  "_1  _______"
  "<U  _______"
  "    __##___"
  "    __##___"
  "    _______");

#if OVERWORLD_HACK

const std::vector<Level::LevelEntrance> World1Entrances = {
  { Stephen{9, 6, 0, Up},      "ABC", &TheAnchorage },
  { Stephen{3, 11, 0, Right},  "DFQ", &TheClover },
  { Stephen{21, 9, 0, Right},  "EH",  &BurningWharf },
  { Stephen{20, 10, 0, Left},  "G",   &BaysNeck },
  { Stephen{10, 12, 0, Up},    "IL",  &InletShore },
  { Stephen{14, 16, 0, Down},  "J",   &HappyPool },
  { Stephen{25, 14, 0, Left},  "KO",  &Eastreach },
  { Stephen{21, 15, 0, Right}, "MN",  &LittleFire },
  { Stephen{4, 17, 0, Up},     "PU",  &Seafinger },
  { Stephen{12, 17, 0, Up},    "R",   &MaidensWalk },
  { Stephen{5, 17, 0, Up},     "ST",  &MerchantsElegy },
  { Stephen{21, 17, 0, Left},  "VW",  &ComelyHearth },
  { Stephen{11, 21, 0, Down},  "XY",  &FieryJut },
  { Stephen{20, 23, 0, Left},  "Za",  &InfantsBreak },
  { Stephen{20, 24, 0, Right}, "bc",  &Southjaunt },
  { Stephen{23, 28, 0, Up},    "def", &LachrymoseHead },
};

Level OverworldSausage1(30, 33, "World 1 route",
  "                ____       __ "
  "               ______      __ "
  "               ______     ____"
  "   _______     ___11__11111___"
  "   _ _   _________1__    _1___"
  " ____ABC __1_zz______    _____"
  " ____ABC______________    ___ "
  "          __________          "
  "____DD_______________         "
  "    __   ________ _ ___EE__   "
  "    __ __F_______G____H__ _   "
  "   ______F__I_   G__  H__ _   "
  "    ________I_ _JJ______K___  "
  "    ___   _L____   _MM_NKOO__ "
  "___PQQ_   _L___  _ ____N___   "
  "___P_______R___ _  ________   "
  "___  __ST__R___   __ ___ __   "
  "   U___ST_ ____________       "
  "   U_______________VV_WW      "
  "      ___  ____________       "
  "      ___XY__1________        "
  "      ___XY______1____        "
  "      ___  ________ZZa        "
  "            _________a_       "
  "          _ _______ ____      "
  "          _  _______________  "
  "            _ _____b__cdde__  "
  "            __  ___b__c__eff  "
  "             __ ____________  "
  "            _ _ ____          "
  "             ___              "
  "               _              "
  "             __               ",
  Stephen{15, 25, 0, Up},
  {Ladder{18, 5, 0, Up}, Ladder{26, 5, 0, Up}},
  {},
  {},
  Stephen{26, 5, 0, Right},
  World1Entrances);

const std::vector<Level::LevelEntrance> World2Entrances = {
  { Stephen{40, 3, 0, Right},  "AB", &BeautifulHorizon },
  { Stephen{42, 7, 0, Down},   "CD", &ThePaddock },
  { Stephen{36, 17, 0, Right}, "EF", &TheGreatTower },  // its 8 sausages collapse to the 2 that actually block the path
  { Stephen{22, 26, 0, Right}, "GH", &BarrowSet },
  { Stephen{35, 32, 0, Up},    "I",  &SadFarm },
  { Stephen{18, 30, 0, Right}, "JK", &RoughField },
  { Stephen{33, 29, 0, Down},  "LM", &Cove },
  { Stephen{9, 33, 0, Right},  "NP", &TwistyFarm },
  { Stephen{19, 36, 0, Right}, "O",  &FallowEarth },
  { Stephen{45, 39, 0, Right}, "Q",  &EmersonJetty },
};

Level OverworldSausage2(54, 49, "World 2 route",
  "                                      _____           "
  "                                     1__1__           "
  "                                    AB_____           "
  "                                   1AB_____           "
  "                                     211____111       "
  "                                 1  11___CC___1       "
  "                                11 111___DD___1       "
  "                                 _  _111____111       "
  "                               1__1__ ________        "
  "                            1111 11 1 ________        "
  "                            1______________           "
  "                            1______________           "
  "                        11__1______________           "
  "                         1 _ ______________           "
  "                           11______________           "
  "                        11__1______EF______           "
  "                         1 _ ______EF______           "
  "                  ______   11______________           "
  "             111111_11_____________________           "
  "             11111___1111__z1______________           "
  "          _____    ___?71__z1______________           "
  "           ___     ___661__11______________           "
  "                   ___111___1______________           "
  "              11   ________________________           "
  "             1___   ___2___________   11111           "
  "            1_____________111_GG______1___1           "
  "           1____ ________1111_HH_1____1___1           "
  "       1_____  _ ________ __ _________1_1_1           "
  "       1____   __________1111_______I___1_1           "
  "       1__      ________   __1______I___1_1111        "
  "        1__     ________   ___________1_______        "
  "         1__    ____1_111  ___________1_______        "
  "          1______JK_____1     __LM____1111  ___  _    "
  "         ___N  __JK_____1      _LM____?4?_________1 1 "
  "         ___N 2__O_11__        ________?__1__     __  "
  "         _PP_  __O__1__            ______11_1     1_  "
  "            ___________      ____  _QQ_______      _  "
  "                  ___       ______ __________      _  "
  "                            ______     _____       _  "
  "                            ___11__11111______________"
  "                              _1__    _1___    _   _2_"
  "                              ____    _____    _1  ___"
  "                              _____    ___     _      "
  "                              ___              _      "
  "                                              1__     "
  "                                                _     "
  "                                              ____    "
  "                                             ___1_    "
  "                                             _____    ",
  Stephen{39, 41, 0, Right},
  {Ladder{13, 8, 0, Right}, Ladder{5, 9, 0, Left}, Ladder{36, 10, 0, Up}, Ladder{29, 17, 0, Left}, Ladder{13, 20, 0, Up}, Ladder{21, 20, 0, Up}, Ladder{31, 41, 0, Up}, Ladder{39, 41, 0, Up}},
  {},
  {SpecialTile({0, 3}), SpecialTile({0, 3}), SpecialTile({0, 3}), SpecialTile({0, 1, 2, 6, 7, 8})},
  Stephen{13, 20, 0, Left},
  World2Entrances);

const std::vector<Level::LevelEntrance> World3Entrances = {
  { Stephen{57, 9, 2, Right},   "AEF",    &ColdCliff,        {2, 2, 2} },
  { Stephen{40, 9, 1, Down},    "BI",     &ColdHead,         {1, 1} },
  { Stephen{48, 11, 1, Right},  "CD",     &ColdPlateau,      {1, 1} },
  { Stephen{29, 11, 1, Left},   "GHJKL",  &ColdSausage,      {1, 1, 1, 1, 1} },
  { Stephen{14, 14, 2, Up},     "MP",     &ColdHorizon,      {2, 2} },
  { Stephen{29, 17, 0, Left},   "NOS",    &ColdTerrace,      {2, 2, 0} },
  { Stephen{40, 13, 1, Right},  "QTU",    &ColdLadder },
  { Stephen{53, 16, 1, Down},   "RV",     &ColdPit,          {1, 1} },
  { Stephen{67, 18, 0, Right},  "WXY",    &ColdTrail,        {1, 1, 1} },
  { Stephen{16, 20, 0, Up},     "Z",      &ColdGate },
  { Stephen{61, 27, 0, Right},  "abc",    &ColdJag,          {1, 0, 0} },
  { Stephen{42, 31, 0, Up},     "deg",    &ColdFrustration,  {0, 0, 2} },
  { Stephen{59, 30, 0, Up},     "f",      &ColdFinger },
  { Stephen{54, 44, 0, Up},     "hi",     &ColdEscarpment },
};

Level OverworldSausage3(83, 49, "World 3 route",
  "                                       1111                                        "
  "                                       1111                                        "
  "                                       1211                                        "
  "                                       1111                                        "
  "            11111111                   1111  1111111111                            "
  "            11111111                11____   11111111112222                        "
  "            11111111                11____   11111111112AA2                        "
  "            11111111     111111     __1BB1   12221CC1D12EF2                        "
  "            11__________ 1GGHH111111__I111   12321111D12EF2                        "
  "            11__________11JJ11111111__I111   12221111112222__                      "
  "            11__________ 1KKLL111111__1111   1111111111________                    "
  "            22__________ 11111111111__11111111111111111________                    "
  "           2222MM______111NN211__2OO__1111111   _1111111111 111                    "
  "           2  2P2______111____________1111111   _111111111111111_______            "
  "_____      2  2P2______111__1___________QQ___      111111RR11111_______            "
  "____?22277 2_____ _ _ _______SS_1_______TU_______  1V1__1111WW11_______            "
  "____?21111 2______ _ _ _________________TU_______1_1V1__1111XY11_________1111      "
  "____?21111  ______        ____________________   1    __   1XY11________ __ _      "
  " 1    117_________             __   __________   1    __   11111_______ ______     "
  " 1    11 _____Z___             __8_8_8_8         11111__   ____________            "
  " 1         1__Z___             _________         1 11111   ____________            "
  "21          ______             __8_8_8_8         11111     _____________           "
  " 1          ______               __z____                   ______________          "
  " _1         _                    __z_8_8                    222_3__a  ___          "
  " ____________                    __1____  2  _____          1_bc___a _____         "
  "                                 ____8_8_1111_____          1_bc__________   ______"
  "                                 ________11    222      __________11____111111_11  "
  "                                  _1________1_______    ________________11111___1  "
  "                                  _________d_ ____1_____________     _____    ___  "
  "                                    ___  __d1___________________      ___     ___  "
  "                              _    1_     _e__22____3?_f________1             ___  "
  "                              __   1      _e__22_______f______1__             _    "
  "                              ___  1      ____gg______________1______              "
  "                              ____ 1               ________  __ _____              "
  "                              ___111               ________                        "
  "                              ____                 ________                        "
  "                               __                  __hh__222                       "
  "                               _                   ______232_____                  "
  "                                                   ______222_____                  "
  "                                                   ______ _______                  "
  "                                                   __i___ _______                  "
  "                                                   __i___222__222                  "
  "                                                   ______232  222                  "
  "                                                   ______222__222                  "
  "                                                   ____     _____                  "
  "                                                   ____    1_____                  "
  "                                                   ____1_________                  "
  "                                                        ____                       "
  "                                                         11                        ",
  Stephen{72, 28, 0, Left},
  {Ladder{15, 8, 0, Up}, Ladder{59, 9, 1, Left}, Ladder{12, 10, 1, Down}, Ladder{13, 10, 1, Down}, Ladder{37, 10, 0, Right}, Ladder{47, 10, 1, Up}, Ladder{56, 10, 0, Up}, Ladder{56, 10, 1, Up}, Ladder{57, 11, 0, Down}, Ladder{28, 13, 1, Up}, Ladder{30, 13, 0, Up}, Ladder{33, 13, 1, Up}, Ladder{40, 14, 0, Up}, Ladder{28, 15, 0, Up}, Ladder{9, 16, 1, Up}, Ladder{9, 16, 2, Up}, Ladder{9, 16, 3, Up}, Ladder{9, 16, 4, Up}, Ladder{9, 16, 5, Up}, Ladder{9, 16, 6, Up}, Ladder{12, 16, 0, Left}, Ladder{12, 16, 1, Left}, Ladder{72, 16, 0, Right}, Ladder{64, 17, 0, Left}, Ladder{7, 18, 1, Right}, Ladder{7, 18, 2, Right}, Ladder{7, 18, 3, Right}, Ladder{7, 18, 4, Right}, Ladder{7, 18, 5, Right}, Ladder{7, 18, 6, Right}, Ladder{12, 20, 0, Left}, Ladder{1, 23, 0, Up}, Ladder{27, 23, 0, Up}, Ladder{45, 25, 0, Left}, Ladder{47, 25, 0, Down}, Ladder{47, 25, 1, Down}, Ladder{60, 26, 0, Up}, Ladder{34, 27, 0, Right}, Ladder{42, 27, 0, Up}, Ladder{48, 27, 0, Up}, Ladder{48, 27, 1, Up}, Ladder{72, 28, 0, Up}, Ladder{80, 28, 0, Up}, Ladder{45, 31, 0, Right}, Ladder{45, 31, 1, Right}, Ladder{32, 34, 0, Right}, Ladder{58, 35, 0, Down}, Ladder{58, 35, 1, Down}, Ladder{60, 41, 0, Left}, Ladder{60, 41, 1, Left}, Ladder{63, 44, 0, Up}, Ladder{63, 44, 1, Up}, Ladder{60, 45, 0, Left}, Ladder{54, 46, 0, Right}},
  {},
  {SpecialTile({0, 3}), SpecialTile({0, 2}), SpecialTile({0, 2}), SpecialTile({0, 2})},
  Stephen{32, 34, 0, Left},
  World3Entrances);

Level OverworldSausage4(42, 36, "World 4 route",
  "                        1                 "
  "                        _                 "
  "                   _______111_            "
  "                   ____A__121_            "
  "                   ____A__111_            "
  "                   __1________            "
  "                   ____BB_____            "
  "                   ___________          _1"
  "                 111__________   ________1"
  "                 12C__________    _1______"
  "____11111211 222 11C_______DD_    ________"
  "____1____?_1 232______________      ___  _"
  "_EE________1 222__  222________    1_     "
  "____1______1____  _1252____FF___   1      "
  "____11111111_GG_  _1222__________  1      "
  "_________________H________________ 1      "
  "______12_____1___H_________II____111      "
  "______12__________   _____________        "
  "_______1____12221111111111_______         "
  "____________12321111111111______          "
  "???5__1_____12221113111222?____           "
  "??z4__2_____11111J11111111_____           "
  "??z3________11111J11111111_____           "
  "3333_____________111111K_______           "
  "______2________________K_______           "
  "2222__1__________11_______LL___           "
  "___2__1______________    __               "
  "       _____             __               "
  "       ____              __               "
  "       ____                               "
  "       ____                               "
  "       ____                               "
  "       _1__11111                          "
  "       ____    2                          "
  "               3                          "
  "               3                          ",
  Stephen{31, 16, 0, Left},
  {Ladder{27, 5, 0, Up}, Ladder{34, 9, 0, Right}, Ladder{14, 12, 2, Up}, Ladder{23, 12, 0, Left}, Ladder{23, 12, 1, Left}, Ladder{13, 13, 0, Up}, Ladder{13, 13, 1, Up}, Ladder{18, 13, 0, Right}, Ladder{23, 13, 0, Left}, Ladder{23, 13, 1, Left}, Ladder{19, 15, 0, Up}, Ladder{6, 16, 1, Right}, Ladder{32, 16, 0, Right}, Ladder{5, 17, 0, Right}, Ladder{6, 18, 0, Right}, Ladder{7, 18, 1, Up}, Ladder{14, 21, 1, Up}, Ladder{15, 21, 1, Up}, Ladder{24, 23, 0, Up}, Ladder{3, 24, 0, Up}, Ladder{3, 24, 1, Up}, Ladder{3, 24, 2, Up}, Ladder{17, 26, 0, Up}, Ladder{7, 32, 0, Right}, Ladder{15, 32, 0, Down}, Ladder{15, 32, 1, Down}, Ladder{15, 33, 2, Down}},
  {}, // sausages: all shrine-walls + D are inline grid letters
  {SpecialTile({0, 3}), SpecialTile({0, 3}), SpecialTile({0, 3}), SpecialTile({0, 3}), SpecialTile({0, 2}), SpecialTile({0, 3, 4, 5}), SpecialTile({0, 3, 4}), SpecialTile({0, 3, 4}), SpecialTile({0, 2})},
  Stephen{15, 35, 3, Down}, // exit: climb the 1-2-3-3 step-up onto World 5
  {
    { Stephen{26, 6, 0, Right}, "AB", &WretchsRetreat }, // Wretch's Retreat
    { Stephen{15, 15, 0, Down}, "CGH", &CrunchyLeaves, {1, 0, 0} }, // Crunchy Leaves
    { Stephen{25, 13, 0, Up}, "DFI", &ToadsFolly, {2, 0, 1} }, // Toad's Folly
    { Stephen{5, 17, 0, Down}, "E", &GatorPaddock }, // Gator Paddock
    { Stephen{15, 22, 1, Left}, "J", &FoulFen, {1} }, // Foul Fen
    { Stephen{24, 23, 0, Right}, "KL", &SludgeCoast } // Sludge Coast
  });

#endif

std::vector<Level*> tests = {
  &LachrymoseHead,
  &Southjaunt,
  &InfantsBreak,
  &LittleFire,
  &BaysNeck,
  &BurningWharf,
  &Eastreach,
  &ComelyHearth,
  &HappyPool,
  &MaidensWalk,
  &FieryJut,
  &MerchantsElegy,
  &Seafinger,
  &TheClover,
  &InletShore,
  &TheAnchorage,
  &EmersonJetty,
  &SadFarm,
  &Cove,
  &TheGreatTower,
  &ThePaddock,
  &BeautifulHorizon,
  &RoughField,
  &TwistyFarm,
  &FallowEarth,
  &BarrowSet,
  &ColdJag,
  &ColdFinger,
  &ColdEscarpment,
  &ColdFrustration,
  &ColdTrail,
  &ColdCliff,
  &ColdPit,
  &ColdPlateau,
  &ColdHead,
  &ColdLadder,
  &ColdSausage,
  &ColdTerrace,
  &ColdHorizon,
  &ColdGate,
  &WretchsRetreat,
  &ToadsFolly,
  &SludgeCoast,
  &FoulFen,
  &CrunchyLeaves,
  &GatorPaddock,
  &TheGorge,
  &WidowsFinger,
  &Skeleton,
  &SlopeView,
  &LandsEnd,
  &Crater,
  &PressurePoints,
  &OpenBaths,
  &Drumlin,
  &TarryRidge,
  &RoughView,
  &BabyRock,
#if OVERWORLD_HACK
  &OverworldSausage1,
  &OverworldSausage2,
  &OverworldSausage3,
  &OverworldSausage4,
#endif
};
