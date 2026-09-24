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
    if (!handled && !HandleSpearedMotion(dir, handled)) return false;
    if (!handled && !HandleStepMotion(dir, handled)) return false;

    HandleForkReconnect();

    if (!HandleBurnedStep(dir, handled)) return false;

    return true;
}

bool Level3::HandleLadderMotion(Direction dir, bool& handled) {
    // If there isn't a ladder in the target direction, we can't climb. (TODO: Descent?)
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
        if (!IsLadder(_stephen.x + dx, _stephen.y + dy, _stephen.z - 1, dir)) return true;

        // When forkless, stephen can only descend when his back is to the ladder.
        if (!_stephen.HasFork() && _stephen.dir != dir) return true;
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
                    plan.AddSausage(spearedNo, false);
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
            EnactPlan(plan);
        }
        while (IsLadder(_stephen.x, _stephen.y, _stephen.z, dir));

        // Finished climbing the ladder, check if we can step onto the ground.
        // Note that this does *not* indicate that the space is clear -- we're going to push that as we step up.
        auto [dx, dy] = Delta(dir);
        if (!CanWalkOnto(_stephen.x + dx, _stephen.y + dy, _stephen.z)) return false;
        if (IsGrill(_stephen.x + dx, _stephen.y + dy, _stephen.z)) return false; // TODO: I think this is actually legal, and we're just supposed to descend again.

        // The ground is there, so the final movement is a shift *onto* the cell, which should be equivalent to a step motion.
        return HandleStepMotion(dir, handled);
    }

    else {
        assert(!climb);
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
                    if (!CanWalkOnto(speared.x1, speared.y1, speared.z)) return false;
                    if (!CanWalkOnto(speared.x2, speared.y2, speared.z)) return false;
                    plan.AddSausage(spearedNo, false);
                    plan.AddFork();
                } else {
                    // If we haven't speared a sausage, just check that the fork is free to move.
                    if (!CanWalkOnto(_stephen.forkX, _stephen.forkY, _stephen.forkZ)) return false;
                    plan.AddFork();
                }
            }
            EnactPlan(plan);
        }
        while (IsLadder(_stephen.x, _stephen.y, _stephen.z - 1, dir));

        return true; // Reached the ground, so we're done.
    }
}

bool Level3::HandleRotation(Direction dir, bool& handled) {
    // Pressing forward or backwards will move stephen through space, not rotate him.
    if (dir == _stephen.dir || dir == Inverse(_stephen.dir)) return true;
    // If we have speared a sausage, we can't rotate.
    if (GetSpearedSausage() != -1) return true;

    handled = true;

    // We only push sausages while rotating if we have our fork.
    if (_stephen.HasFork()) {
        // If stephen has his fork, it pushes in two directions.
        // First, it pushes in the direction of motion -- and this is required to be unblocked for the move to succeed.
        PlannedMove forkPlan { dir };
        if (!PlanMoveSideways(_stephen.forkX, _stephen.forkY, _stephen.forkZ, forkPlan)) return false;
        forkPlan.AddFork();
        EnactPlan(forkPlan);

        // Then, the fork pushes "behind" us as it completes its rotation. This move can fail, in which case we "bonk".
        PlannedMove bonkPlan { Inverse(_stephen.dir) };
        if (!PlanMoveSideways(_stephen.forkX, _stephen.forkY, _stephen.forkZ, bonkPlan)) {
            // The move failed, so we bring the fork back. However, we still push the sausage(s) in the target direction.
            auto [dx, dy] = Delta(Inverse(dir));
            _stephen.forkX += dx;
            _stephen.forkY += dy;

            return true; // Not an illegal move
        }
        bonkPlan.AddFork();
        EnactPlan(bonkPlan);
        _stephen.forkDir = dir; // The fork should end up facing the same way as stephen, i.e. pointing in the direction we pushed.

    }

    // TODO. I need some kind of 'rotation' flag on the plan, maybe?
    // PlannedMove hatRotation { dir };
    // PlanHatRotation(_stephen.x, _stephen.y, _stephen.z, hatRotation);
    // EnactPlan(hatRotation);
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

    // If stephen himself can't move, we need to reject the overall move, not fall through to something else.
    if (!PlanMoveSideways(_stephen.x, _stephen.y, _stephen.z, plan)) return false;
    plan.AddStephen();

    handled = true; // We are on a sausage which can roll

    s8 spearedNo = GetSpearedSausage();
    if (spearedNo != -1) {
        Sausage speared = _sausages[spearedNo];

        PlannedMove spearedPlan { dir };
        spearedPlan.AddSausage(spearedNo, false);
        if (PlanMoveSideways(speared.x1, speared.y1, speared.z, spearedPlan) && 
            PlanMoveSideways(speared.x2, speared.y2, speared.z, spearedPlan)) {
            // The speared sausage can move -- fold it into the main plan.
            if (!plan.Adopt(spearedPlan)) return false;
        } else {
            // If the speared sausage cannot move, we can salvage by unspearing, but only if we're moving exactly backwards.
            if (dir != _stephen.dir) return false;
        }
        plan.AddFork();

    } else {
        // If we're not speared, we check the fork's movement directly.
        PlannedMove forkPlan { dir };
        if (PlanMoveSideways(_stephen.forkX, _stephen.forkY, _stephen.forkZ, forkPlan)) {
            // The fork can move -- fold it into the main plan.
            if (!plan.Adopt(forkPlan)) return false;
        } else {
            // If the fork can't move, we can salvage by spearing, but only if we're moving exactly forwards.
            if (dir != Inverse(_stephen.dir)) return false;
        }
        plan.AddFork();
    }

    // TODO:
    // Log rolling (sigh)
    // Supportability checks

    return true;
}

bool Level3::PlanMoveUpwards(s8 x, s8 y, s8 z, PlannedMove& plan) const {
    z += 1; // We are always analyzing the cell above the requested one.
    if (IsWall(x, y, z)) return false;

    if (!_stephen.HasFork()) {
        if (_stephen.forkX == x && _stephen.forkY == y && _stephen.forkZ == z) {
            plan.AddFork();
            return PlanMoveUpwards(x, y, z, plan);
        }
    }

    // We are not using GetSausage so we can check the bitmask.
    for (s8 i = 0; i < NUM_SAUSAGES; i++) {
        if (plan.MoveSausage(i)) continue;

        Sausage sausage = _sausages[i];
        if (sausage.IsAt(x, y, z)) {
            plan.AddSausage(i, false);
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

    if (!_stephen.HasFork()) {
        if (_stephen.forkX == x && _stephen.forkY == y && _stephen.forkZ == z) {
            PlannedMove forkPlan { plan.dir };
            if (!PlanMoveSideways(x, y, z, forkPlan)) {
                // If the plan failed, and there were no sausages to move, we are pushing the fork into a wall.
                if (forkPlan.sausagesToMove == 0) return false;
                // On the other hand, if there were sausages (but they weren't able to move), the fork can just spear into them.
            }
            plan.AddFork();
            return true;
        }
    }

    // We are not using GetSausage so we can check the bitmask.
    for (s8 i = 0; i < NUM_SAUSAGES; i++) {
        if (plan.MoveSausage(i)) continue;

        Sausage sausage = _sausages[i];
        if (sausage.IsAt(x, y, z)) {
            plan.AddSausage(i, true); // TODO: I don't know for sure that lateral motion is always *rolling* motion. We'll try it for now, though.
            return PlanMoveSideways(sausage.x1, sausage.y1, sausage.z, plan) &&
                   PlanMoveSideways(sausage.x2, sausage.y2, sausage.z, plan);
        }
    }

    return true; // Empty space
}

bool Level3::PlanHatRotation(s8 x, s8 y, s8 z, PlannedMove& plan) const {
    // TODO AAAAAAAAAAAAH
    return true;
}

void Level3::EnactPlan(const PlannedMove& plan) {
    for (u8 i = 0; i < NUM_SAUSAGES; i++) {
        if (plan.MoveSausage(i)) {
            Sausage& sausage = _sausages[i];
            if (!_stephen.HasFork() && sausage.IsAt(_stephen.forkX, _stephen.forkY, _stephen.forkZ)) {
                // If the fork is dropped and embedded in a sausage, it moves with the sausage.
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
                sausage.flags ^= Sausage::Flags::Rolled;
            }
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
}

s8 Level3::GetSpearedSausage() {
    if (!_stephen.HasFork()) return -1;
    return GetSausage(_stephen.forkX, _stephen.forkY, _stephen.forkZ);
}
