#include "Level3.h"

State Level3::GetState(bool sort) const {
    State state{_stephen};
    assert(sizeof(state.sausages) / sizeof(Sausage) == _sausages.Size());
    if (sort) {
        // Sorting sausages reduces the number of redundant states (especially in large-sausage levels).
        _sausages.SortedCopyIntoArray(state.sausages, sizeof(state.sausages), [](const Sausage& a, const Sausage& b) -> s8 {
            if (a.x1 != b.x1) return a.x1 - b.x1;
            if (a.y1 != b.y1) return a.y1 - b.y1;
            if (a.z != b.z) return a.z - b.z;
            if (a.x2 != b.x2) return a.x2 - b.x2;
            if (a.y2 != b.y2) return a.y2 - b.y2;
            if (a.flags != b.flags) return a.flags - b.flags;
            return 0;
        });
    } else {
        // However, we need consistent sausage indices for realtime cost computations.
        _sausages.CopyIntoArray(state.sausages, sizeof(state.sausages));
    }

    return state;
}

void Level3::SetState(const State& state) {
    _stephen = state.stephen;
    _sausages.CopyFromArray(state.sausages, sizeof(state.sausages));
}

bool Level3::Move(Direction dir) {
    bool handled = false;

    if (!HandleLadderMotion(dir, handled)) return false;
    if (!handled && !HandleRotation(dir, handled)) return false;
    if (!handled && !HandleLogRolling(dir, handled)) return false;
    if (!handled && !HandleStepMotion(dir, handled)) return false;

    if (!Settle()) return false;

    if (IsGrill(_stephen.x, _stephen.y, _stephen.z)) {
        return Move(Inverse(dir));
    }

    return true;
}

bool Level3::HandleLadderMotion(Direction dir, bool& handled) {
    bool climb = false;
    if (IsLadder(_stephen.x, _stephen.y, _stephen.z, dir)) {
        // When forkless, stephen can only climb when he's facing the ladder.
        if (!_stephen.HasFork() && _stephen.dir != dir) return true;
        // When holding a fork, stephen can only climb to his sides.
        if (_stephen.HasFork() && (_stephen.dir == dir || _stephen.dir == Inverse(dir))) return true;

        climb = true;
    } else {
        // When climbing down a ladder, it will be laterally offset and one tile below (the reverse of how we step off of it onto the ground)
        auto [dx, dy] = Delta(dir);
        if (!IsLadder(_stephen.x + dx, _stephen.y + dy, _stephen.z - 1, Inverse(dir))) return true;

        // When forkless, stephen can only descend when his back is to the ladder.
        if (!_stephen.HasFork() && _stephen.dir != Inverse(dir)) return true;
        // When holding a fork, stephen can only descend to his sides.
        if (_stephen.HasFork() && (_stephen.dir == dir || _stephen.dir == Inverse(dir))) return true;
    }

    handled = true; // We have now determined that we can, in fact, do a ladder motion.

    if (climb) {
        // Climb up while there is still a ladder in our cell (facing the right direction)
        do {
            // Fork moves first (not that it matters tremendously in this case).
            PlannedMove plan { Direction::Jump };
            if (_stephen.HasFork()) {
                s8 spearedNo = GetSausage(_stephen.forkX, _stephen.forkY, _stephen.forkZ);
                if (spearedNo != -1) {
                    // If we've speared a sausage, both of its ends move (and we don't need to think about the fork)
                    plan.AddSausage(spearedNo, Motion::Speared);
                    Sausage speared = _sausages[spearedNo];
                    if (!PlanMoveUpwards(speared.x1, speared.y1, speared.z, plan)) return false;
                    if (!PlanMoveUpwards(speared.x2, speared.y2, speared.z, plan)) return false;
                    plan.AddFork();
                } else {
                    // If we haven't speared a sausage, just check that the fork is free to move.
                    if (!PlanMoveUpwards(_stephen.forkX, _stephen.forkY, _stephen.forkZ, plan)) return false;
                    plan.AddFork();
                }
            }
            if (!PlanMoveUpwards(_stephen.x, _stephen.y, _stephen.z, plan)) return false;
            plan.AddStephen();
            if (!EnactPlan(plan)) return false;
        }
        while (IsLadder(_stephen.x, _stephen.y, _stephen.z, dir));

        // TODO: I think this is the wrong place for this code. We should be checking for solid ground more centrally,
        // ideally somewhere before we add stephen to the plan.
        // Once we're done, this can just directly call HandleStepMotion.

        // Finished climbing the ladder, check if we can step onto the ground.
        // Note that this does *not* indicate that the space is clear -- we're going to push that as we step up.
        auto [dx, dy] = Delta(dir);
        if (!CanWalkOnto(_stephen.x + dx, _stephen.y + dy, _stephen.z)) return false;
        if (IsGrill(_stephen.x + dx, _stephen.y + dy, _stephen.z)) return false; // TODO: I think this is actually legal, and we're just supposed to descend again?

        // The ground is there, so the final movement is a shift *onto* the cell, which should be equivalent to a step motion.
        return HandleStepMotion(dir, handled);
    }

    else {
        // Start by moving on top of the ladder
        if (!HandleStepMotion(dir, handled)) return false;

        // Then, descend until we reach the ground
        do {
            // If stephen can stand at his current position (ground, or a sausage) then we stop descending.
            if (CanWalkOnto(_stephen.x, _stephen.y, _stephen.z)) break;
            PlannedMove plan { Direction::Crouch };
            plan.AddStephen();

            // Gravity will handle all of our carrying, so we just need to check if we intersect with anything while descending.
            // Since all sausages are settled, any solid object is immovable, and will cause the move to fail, so we call CanWalkOnto.
            if (_stephen.HasFork()) {
                s8 spearedNo = GetSausage(_stephen.forkX, _stephen.forkY, _stephen.forkZ);
                if (spearedNo != -1) {
                    // If we've speared a sausage, both of its ends move (and we don't need to think about the fork)
                    Sausage speared = _sausages[spearedNo];
                    if (CanWalkOnto(speared.x1, speared.y1, speared.z)) return false;
                    if (CanWalkOnto(speared.x2, speared.y2, speared.z)) return false;
                    plan.AddSausage(spearedNo, Motion::Speared);
                    plan.AddFork();
                } else {
                    // If we haven't speared a sausage, just check that the fork is free to move.
                    if (CanWalkOnto(_stephen.forkX, _stephen.forkY, _stephen.forkZ)) return false;
                    plan.AddFork();
                }
            }
            if (!EnactPlan(plan)) return false;
        }
        while (IsLadder(_stephen.x, _stephen.y, _stephen.z - 1, Inverse(dir)));

        return true; // Reached the ground, so we're done.
    }
}

bool Level3::HandleRotation(Direction dir, bool& handled) {
    // Pressing forward or backwards will move stephen through space, not rotate him.
    if (dir == _stephen.dir || dir == Inverse(_stephen.dir)) return true;
    // If we have speared a sausage, we can't rotate.
    if (_stephen.HasFork() && GetSpearedSausage() != -1) return true;

    handled = true;

    // We only push sausages while rotating if we have our fork.
    if (_stephen.HasFork()) {
        // If stephen has his fork, it pushes in two directions.
        // First, it pushes in the direction of motion -- and this is required to be unblocked for the move to succeed.
        PlannedMove bonkPlan { dir };
        bonkPlan.canCarry = false;
        if (!PlanMoveSideways(_stephen.forkX, _stephen.forkY, _stephen.forkZ, bonkPlan)) return false;
        if (!EnactPlan(bonkPlan)) return false;

        // Then, the fork pushes "behind" us as it completes its rotation. This move can fail, in which case we "bonk".
        PlannedMove pushPlan { Inverse(_stephen.dir) };
        pushPlan.canCarry = false;
        if (!PlanMoveSideways(_stephen.forkX + bonkPlan.dx, _stephen.forkY + bonkPlan.dy, _stephen.forkZ, pushPlan)) return true;
        if (!EnactPlan(pushPlan)) return false;
        _stephen.forkX += bonkPlan.dx + pushPlan.dx;
        _stephen.forkY += bonkPlan.dy + pushPlan.dy;
    }

    bool clockwise = false;
    if      (_stephen.dir == Up)    clockwise = (dir == Right);
    else if (_stephen.dir == Right) clockwise = (dir == Down);
    else if (_stephen.dir == Down)  clockwise = (dir == Left);
    else if (_stephen.dir == Left)  clockwise = (dir == Up);

    for (s8 z = _stephen.z + 1; z < 16; z++) {
        bool rotated = false; // Indicates if anything (sausage or fork) was rotated at this level.

        if (!_stephen.HasFork() && _stephen.forkX == _stephen.x && _stephen.forkY == _stephen.y && _stephen.forkZ == z) {
            // Forks rotate with no requirements.
            if      (_stephen.forkDir == Up)    _stephen.forkDir = (clockwise ? Right : Left);
            else if (_stephen.forkDir == Right) _stephen.forkDir = (clockwise ? Down : Up);
            else if (_stephen.forkDir == Down)  _stephen.forkDir = (clockwise ? Left : Right);
            else if (_stephen.forkDir == Left)  _stephen.forkDir = (clockwise ? Up : Down);
            rotated = true;
        }

        // This only returns false when we make an illegal move (like burning a sausage).
        if (!HandleSausageRotation(z, clockwise, rotated)) return false;
        if (!rotated) break;
    }

    // Finally, rotate stephen to face the direction we pushed.
    // Note: If stephen is holding his fork, its direction is implied (and doesn't need to change explicitly).
    _stephen.dir = dir;

    return true;
}

bool Level3::HandleSausageRotation(s8 z, bool clockwise, bool& rotated) {
    s8 sausageNo = GetSausage(_stephen.x, _stephen.y, z);
    if (sausageNo == -1) return true;

    Sausage& sausage = _sausages[sausageNo];

    Direction bonkDir = None;
    Direction pushDir = None;
    s8* x = nullptr;
    s8* y = nullptr;

    // Case 1: Sausage is pointing Up
    if (sausage.x1 == _stephen.x && sausage.y1 == _stephen.y - 1) {
        bonkDir = (clockwise ? Right : Left);
        pushDir = Down;
        x = &sausage.x1;
        y = &sausage.y1;

    // Case 2: Sausage is pointing Down
    } else if (sausage.x2 == _stephen.x && sausage.y2 == _stephen.y + 1) {
        bonkDir = (clockwise ? Left : Right);
        pushDir = Up;
        x = &sausage.x2;
        y = &sausage.y2;

    // Case 3: Sausage is pointing Left
    } else if (sausage.x1 == _stephen.x - 1 && sausage.y1 == _stephen.y) {
        bonkDir = (clockwise ? Up : Down);
        pushDir = Right;
        x = &sausage.x1;
        y = &sausage.y1;

    // Case 4: Sausage is pointing Right
    } else if (sausage.x2 == _stephen.x + 1 && sausage.y2 == _stephen.y) {
        bonkDir = (clockwise ? Down : Up);
        pushDir = Left;
        x = &sausage.x2;
        y = &sausage.y2;

    } else { assert(false); }

    if (CanWalkOnto(*x, *y, z)) return true; // Supported on the far side, so we won't rotate.

    PlannedMove bonkPlan { bonkDir };
    if (!PlanMoveSideways(*x, *y, z, bonkPlan)) return true; // Sausage cannot rotate, but not an illegal move.
    if (!EnactPlan(bonkPlan)) return false;
    auto [dx, dy] = Delta(bonkPlan.dir);

    // If the push fails, the sausage bonks does not move -- but anything it bonked, does.
    PlannedMove pushPlan { pushDir };
    if (!PlanMoveSideways(*x + dx, *y + dy, z, pushPlan)) return true; // Sausage bonks, not an illegal move
    if (!EnactPlan(pushPlan)) return false;

    // We are rotating the sausage by directly manipulating the coordinates.
    rotated = true;
    *x += dx;
    *y += dy;
    std::tie(dx, dy) = Delta(pushPlan.dir);
    *x += dx;
    *y += dy;
    sausage.Normalize();

    if (!CookSausage(sausage)) return false;
    return true;
}


bool Level3::HandleLogRolling(Direction dir, bool& handled) {
    // Stephen can only log roll when he is standing on a sausage.
    s8 sausageNo = GetSausage(_stephen.x, _stephen.y, _stephen.z - 1);
    if (sausageNo == -1) return true;

    // If we are moving parallel to the sausage, we will not roll.
    // We already know we are not turning (because HandleRotation would have handled it).
    Sausage sausage = _sausages[sausageNo];
    if (sausage.IsHorizontal() && dir != Up && dir != Down) return true;
    if (sausage.IsVertical() && dir != Left && dir != Right) return true;

    // The sausage (and everything else) will be moving in the opposite direction from our button press.
    // If the sausage itself cannot move in the direction, stephen will not log roll, and we should fall back to standard motion.
    PlannedMove plan { Inverse(dir) };
    if (!PlanMoveSideways(sausage.x1, sausage.y1, sausage.z, plan)) return true;
    if (!PlanMoveSideways(sausage.x2, sausage.y2, sausage.z, plan)) return true;
    plan.AddSausage(sausageNo, Motion::Rolled);

    // If stephen himself can't move, we need to reject the overall move, not fall through to something else.
    if (!PlanMoveSideways(_stephen.x, _stephen.y, _stephen.z, plan)) return false;
    plan.AddStephen();

    handled = true; // We are on a sausage which can roll

    if (!PlanStepMotion(plan)) return false;
    if (!EnactPlan(plan)) return false;

    return true;
}

bool Level3::HandleStepMotion(Direction dir, bool& handled) {
    handled = true;

    PlannedMove plan { dir };
    if (!PlanStepMotion(plan)) return false;
    if (!EnactPlan(plan)) return false;
    return true;
}

bool Level3::Settle() {
    // Sadly there's not really another good way to deal with gravity other than checking everything.
    // There is some efficiency we could gain by (e.g.) marking a radius around where the move happened,
    // or keeping track of "nearby" objects that might be affected,
    // but for now, we're just iterating everything.

    s8 minZ = 0x7F;
    s8 maxZ = 0;
    for (const Sausage& sausage : _sausages) {
        if (sausage.z < minZ) minZ = sausage.z;
        if (sausage.z > maxZ) maxZ = sausage.z;
    }
    if (_stephen.forkZ < minZ) minZ = _stephen.forkZ;
    if (_stephen.forkZ > maxZ) maxZ = _stephen.forkZ;
    if (_stephen.z < minZ) minZ = _stephen.z;
    if (_stephen.z > maxZ) maxZ = _stephen.z;

    // As we iterate through the depths, we check for stephen first, since he will drop under all circumstances.
    // Then we handle the fork and sausages, which are contingent on where stephen ends up, since he can catch the fork.
    for (s8 z = minZ; z < maxZ + 1; z++) {
        if (_stephen.z == z) {
            for (; _stephen.z >= 0; _stephen.z--) {
                if (CanWalkOnto(_stephen.x, _stephen.y, _stephen.z)) break;
            }
            if (_stephen.z < 0) return false; // We fell out of the world.

            // If we had the fork but are now at another Z level, we dropped it.
            if (_stephen.HasFork()) {
                if (_stephen.z != _stephen.forkZ) _stephen.forkDir = _stephen.dir;
            } else {
                // Check if we've grabbed the fork after settling. Other paths will check on their own.
                (void)GrabFork();
            }
        }

        // If the fork is in a sausage, it cannot drop.
        s8 spearedNo = GetSpearedSausage();
        if (!_stephen.HasFork() && spearedNo == -1 && _stephen.forkZ == z) {
            for (; _stephen.forkZ >= 0; _stephen.forkZ--) {
                if (CanWalkOnto(_stephen.forkX, _stephen.forkY, _stephen.forkZ)) break;
                // As stephen obviously cannot walk onto himself, CanWalkOnto does not check for stephen himself.
                // TODO: This may need to change if other things need to check for supportability from stephen.
                if (_stephen.x == _stephen.forkX && _stephen.y == _stephen.forkY && _stephen.z == _stephen.forkZ - 1) break;

                // It is possible for us to grab the fork, in which case it stops falling.
                if (GrabFork()) break;
            }
            if (_stephen.forkZ < 0) return false; // The fork fell out of the world.
        }

        for (u8 i = 0; i < NUM_SAUSAGES; i++) {
            Sausage& sausage = _sausages[i];
            if (sausage.z != z) continue;

            if (_stephen.HasFork() && i == spearedNo) continue; // Speared by a held fork, so it cannot drop

            for (; sausage.z >= 0; sausage.z--) {
                if (i == spearedNo) {
                    _stephen.forkZ = sausage.z;

                    // It is possible for us to grab the speared sausage, in which case it stops falling.
                    if (GrabFork()) break;
                }

                if (CanWalkOnto(sausage.x1, sausage.y1, sausage.z)) break;
                if (CanWalkOnto(sausage.x2, sausage.y2, sausage.z)) break;

                if (sausage.IsAt(_stephen.x, _stephen.y, _stephen.z + 1)) break;
                if (sausage.IsAt(_stephen.forkX, _stephen.forkY, _stephen.forkZ + 1)) break;
            }
            if (sausage.z < 0) return false; // The sausage fell out of the world.
            if (sausage.z < z) { // The sausage moved, so it may need to be re-cooked
                if (!CookSausage(sausage)) return false;
            }
        }
    }

    return true;
}

bool Level3::PlanStepMotion(PlannedMove& plan) const {
    s8 spearedNo = GetSpearedSausage();
    if (_stephen.HasFork() && spearedNo != -1) {
        Sausage speared = _sausages[spearedNo];

        // Separately check if the speared sausage can move, to determine if we need to unspear.
        PlannedMove spearedPlan { plan.dir };
        spearedPlan.AddSausage(spearedNo, Motion::Speared);
        if (PlanMoveSideways(speared.x1, speared.y1, speared.z, spearedPlan) && 
            PlanMoveSideways(speared.x2, speared.y2, speared.z, spearedPlan)) {
            // The speared sausage can move -- fold it into the main plan.
            plan.Adopt(spearedPlan);
            plan.AddFork();

            // Check for sausages carried on top of the speared sausage.
            PlanCarry(speared.x1, speared.y1, speared.z, plan);
            PlanCarry(speared.x2, speared.y2, speared.z, plan);
        } else {
            // If the speared sausage cannot move, we can salvage by unspearing, but only if we're moving exactly backwards.
            if (plan.dir != Inverse(_stephen.dir)) return false;
            plan.AddFork();
        }
    } else if (_stephen.HasFork()) {
        // If we're not speared, we check the fork's movement directly.
        PlannedMove forkPlan { plan.dir };
        if (PlanMoveSideways(_stephen.forkX, _stephen.forkY, _stephen.forkZ, forkPlan)) {
            // The fork can move -- fold it into the main plan.
            forkPlan.AddFork();
            plan.Adopt(forkPlan);
        } else {
            // If the fork can't move, we can salvage by spearing, but only if we're moving exactly forwards and into a sausage.
            if (plan.dir != _stephen.dir) return false;
            if (!_stephen.HasFork()) return false;
            if (GetSausage(_stephen.forkX + plan.dx, _stephen.forkY + plan.dy, _stephen.forkZ) == -1) return false;
            plan.AddFork();
        }

        PlanCarry(_stephen.forkX, _stephen.forkY, _stephen.forkZ, plan);
    }

    if (!PlanMoveSideways(_stephen.x, _stephen.y, _stephen.z, plan)) return false;
    plan.AddStephen();
    PlanCarry(_stephen.x, _stephen.y, _stephen.z, plan);
    return true;
}

bool Level3::PlanMoveUpwards(s8 x, s8 y, s8 z, PlannedMove& plan) const {
    z += 1; // We are always analyzing the cell above the requested one.
    if (IsWall(x, y, z)) return false;

    if (!_stephen.HasFork()) {
        if (_stephen.forkX == x && _stephen.forkY == y && _stephen.forkZ == z) {
            // A fork in a sausage will be handled by the sausage loop below.
            if (GetSpearedSausage() == -1) {
                plan.AddFork();
                return PlanMoveUpwards(x, y, z, plan);
            }
        }
    }

    // We are not using GetSausage so we can check the bitmask.
    for (s8 i = 0; i < NUM_SAUSAGES; i++) {
        if (plan.MoveSausage(i)) continue;

        Sausage sausage = _sausages[i];
        if (sausage.IsAt(x, y, z)) {
            plan.AddSausage(i, Motion::Lifted);
            return PlanMoveUpwards(sausage.x1, sausage.y1, sausage.z, plan) &&
                   PlanMoveUpwards(sausage.x2, sausage.y2, sausage.z, plan);
        }
    }

    return true; // Empty space
}

bool Level3::PlanMoveSideways(s8 x, s8 y, s8 z, PlannedMove& plan) const {
    // We are always analyzing the cell in front of the requested one.
    x += plan.dx;
    y += plan.dy;

    if (IsWall(x, y, z)) return false;

    s8 sausageNo = GetSausage(x, y, z);
    if (sausageNo != -1) {
        // Skip if the sausage is planned to move, but still fall through to the PlanCarry below.
        if (!plan.MoveSausage(sausageNo)) {
            // Sausages only roll if they are pushed "the short way". If they are pushed "the long way", they just slide.
            bool roll = false;
            Sausage sausage = _sausages[sausageNo];
            if (sausage.IsHorizontal()) roll = (plan.dir == Up || plan.dir == Down);
            else                        roll = (plan.dir == Left || plan.dir == Right);

            plan.AddSausage(sausageNo, roll ? Motion::Rolled : Motion::Slid);
            if (!PlanMoveSideways(sausage.x1, sausage.y1, sausage.z, plan)) return false;
            if (!PlanMoveSideways(sausage.x2, sausage.y2, sausage.z, plan)) return false;
            // Fall through to the PlanCarry below if the sausage can move
        }
    }

    // The fork can be pushed individually if it's detached and not inside a sausage.
    else if (!_stephen.HasFork() && _stephen.forkX == x && _stephen.forkY == y && _stephen.forkZ == z) {
        PlannedMove forkPlan { plan.dir };
        if (PlanMoveSideways(x, y, z, forkPlan)) {
            plan.AddFork();
            plan.Adopt(forkPlan);
        } else {
            auto [dx, dy] = Delta(_stephen.forkDir);
            if (GetSausage(_stephen.forkX + dx, _stephen.forkY + dy, _stephen.forkZ) != -1) {
                // If the fork can't move, but is facing a sausage, it will instead spear into that sausage.
                // If the fork is facing in the direction of the push, it is moved -- otherwise a sausage moves into it.
                if (_stephen.forkDir == plan.dir) plan.AddFork();
            } else {
                return false;
            }
        }
    }

    // Check to see if we carried anything along from our original position.
    // We only run this after we've pushed all the sausages so supportability considers sausages that are part of the plan.
    PlanCarry(x - plan.dx, y - plan.dy, z, plan);

    return true; // Empty space
}

void Level3::PlanCarry(s8 x, s8 y, s8 z, PlannedMove& plan) const {
    if (!plan.canCarry) return;

    // We are analyzing the cell above the requested one.
    z++;

    s8 sausageNo = GetSausage(x, y, z);
    if (sausageNo != -1) {
        // If the other end of the sausage is supported, it won't move.
        Sausage sausage = _sausages[sausageNo];
        s8 otherX = (x == sausage.x1 ? sausage.x2 : sausage.x1);
        s8 otherY = (y == sausage.y1 ? sausage.y2 : sausage.y1);

        if (IsWall(otherX, otherY, z - 1)) return;
        if (!_stephen.HasFork() && _stephen.forkX == otherX && _stephen.forkY == otherY && _stephen.forkZ == z - 1) return;
        if (_stephen.x == otherX && _stephen.y == otherY && _stephen.z == z - 1) return;
        s8 supportingSausageNo = GetSausage(otherX, otherY, z - 1);
        if (supportingSausageNo != -1 && !plan.MoveSausage(supportingSausageNo)) return; // If supporting sausage is not moving, we won't move.

        // TODO: I think we need to check for double-moves here.

        // Early-ish exit once we've determined that this sausage is being carried.
        if (plan.MoveSausage(sausageNo)) {
            plan.AddSausage(sausageNo, Motion::Carried);
            return;
        }

        PlannedMove carryPlan { plan.dir };
        carryPlan.AddSausage(sausageNo, Motion::Carried); // Carried sausages do not roll. Added first so we don't push ourselves.
        // If the carry can't move that just means the plan doesn't change.
        if (!PlanMoveSideways(sausage.x1, sausage.y1, z, carryPlan)) return;
        if (!PlanMoveSideways(sausage.x2, sausage.y2, z, carryPlan)) return;

        // Adopt the carried sausage (and anything it pushed) in the original plan.
        plan.Adopt(carryPlan);
    } else if (!_stephen.HasFork()) {
        if (_stephen.forkX == x && _stephen.forkY == y && _stephen.forkZ == z) {
            // A carried fork does not spear -- it must be pushed directly. A failing move here is terminal.
            if (!PlanMoveSideways(_stephen.forkX, _stephen.forkY, _stephen.forkZ, plan)) return;

            PlannedMove carryPlan { plan.dir };
            carryPlan.AddFork();
            if (!PlanMoveSideways(_stephen.forkX, _stephen.forkY, _stephen.forkZ, carryPlan)) return;

            // Adopt the carried fork (and anything it pushed) into the original plan.
            plan.Adopt(carryPlan);
        }
    }
}

bool Level3::EnactPlan(const PlannedMove& plan) {
    for (u8 i = 0; i < NUM_SAUSAGES; i++) {
        if (plan.MoveSausage(i)) {
            Sausage& sausage = _sausages[i];
            if (!_stephen.HasFork() && sausage.IsAt(_stephen.forkX, _stephen.forkY, _stephen.forkZ)) {
                // If the fork is dropped and embedded in a sausage, it moves with the sausage.
                assert(!plan.moveFork);
                _stephen.forkX += plan.dx;
                _stephen.forkY += plan.dy;
                _stephen.forkZ += plan.dz;

                // Furthermore, if the sausage rolls, then the fork rolls with it.
                if (plan.RollSausage(i)) {
                    if (sausage.IsHorizontal() && (_stephen.forkDir == Up || _stephen.forkDir == Down)) {
                        _stephen.forkDir = Inverse(_stephen.forkDir);
                    } else if (sausage.IsVertical() && (_stephen.forkDir == Left || _stephen.forkDir == Right)) {
                        _stephen.forkDir = Inverse(_stephen.forkDir);
                    } else {
                        // UNLESS the sausage was speared vertically, in which case the fork just "spins in place".
                    }
                }
            }

            sausage.x1 += plan.dx;
            sausage.x2 += plan.dx;
            sausage.y1 += plan.dy;
            sausage.y2 += plan.dy;
            sausage.z += plan.dz;

            if (plan.RollSausage(i)) {
                u8 cookA = sausage.flags & (Sausage::Flags::Cook1A | Sausage::Flags::Cook2A);
                u8 cookB = sausage.flags & (Sausage::Flags::Cook1B | Sausage::Flags::Cook2B);
                sausage.flags = (cookA << 1) | (cookB >> 1);
            }

            // The sausage is guaranteed to have moved in this plan, so it should be (re)cooked.
            if (!CookSausage(sausage)) return false;
        }
    }

    if (plan.moveFork) {
        _stephen.forkX += plan.dx;
        _stephen.forkY += plan.dy;
        _stephen.forkZ += plan.dz;
    }

    if (plan.moveStephen) {
        _stephen.x += plan.dx;
        _stephen.y += plan.dy;
        _stephen.z += plan.dz;
    }

    return true;
}

bool Level3::CookSausage(Sausage& sausage) const {
    u8 toCook = 0;
    if (IsGrill(sausage.x1, sausage.y1, sausage.z)) toCook |= Sausage::Cook1A;
    if (IsGrill(sausage.x2, sausage.y2, sausage.z)) toCook |= Sausage::Cook2A;
    if (toCook == 0) return true;

    if (sausage.flags & toCook) return false; // Burned
    sausage.flags |= toCook;
    return true;
}

bool Level3::GrabFork() {
    if (_stephen.dir != _stephen.forkDir) return false; // Also implies forkDir != None
    if (_stephen.z != _stephen.forkZ) return false;

    auto [dx, dy] = Delta(_stephen.dir);
    if (_stephen.x + dx != _stephen.forkX) return false;
    if (_stephen.y + dy != _stephen.forkY) return false;

    _stephen.forkDir = None; // We have grabbed the fork.
    return true;
}
