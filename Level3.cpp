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

    Settle();

    if (!HandleBurnedStep(dir, handled)) return false;

    Settle();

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
    // Or maybe... 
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

    if (!PlanStepMotion(plan)) return false;
    EnactPlan(plan);

    return true;
}

bool Level3::HandleStepMotion(Direction dir, bool& handled) {
    handled = true;

    PlannedMove plan { dir };
    if (!PlanStepMotion(plan)) return false;
    EnactPlan(plan);
    return true;
}

void Level3::Settle() {
    // yep. 

    // AI says:
    // 1. Check for unsupported sausages (noting that a held fork is a support)
    // 2. repeat (which seems slow)
    // Maybe we do z-indexing here?
    // ... or we could do a plan, again. That sounds smart. Plan upwards from every unsupported sausage.
    // or not. What if we drop twice? That would be annoying.
    // Yeah I'm a fan of the z-index approach. Nothing can really /fail/ here, which is why it's not in the spirit of a Plan function.


    // Finally, check if we have picked up our fork, since it may have dropped into our hands
    // Note: Dir being equal implies !HasFork() because then we would have forkDir == None
    if (_stephen.dir == _stephen.forkDir && _stephen.z == _stephen.forkZ) {
        auto [dx, dy] = Delta(_stephen.dir);
        if (_stephen.x + dx == _stephen.forkX && _stephen.y + dy == _stephen.forkY) {
            _stephen.forkDir = None; // We now have picked up the fork
        }
    }
}

bool Level3::PlanStepMotion(PlannedMove& plan) const {
    s8 spearedNo = GetSpearedSausage();
    if (spearedNo != -1) {
        if (!PlanMoveSideways(_stephen.x, _stephen.y, _stephen.z, plan)) return false;
        plan.AddStephen();

        Sausage speared = _sausages[spearedNo];

        // Separately check if the speared sausage can move, to determine if we need to unspear.
        PlannedMove spearedPlan { plan.dir };
        spearedPlan.AddSausage(spearedNo, false);
        if (PlanMoveSideways(speared.x1, speared.y1, speared.z, spearedPlan) && 
            PlanMoveSideways(speared.x2, speared.y2, speared.z, spearedPlan)) {
            // The speared sausage can move -- fold it into the main plan.
            if (!plan.Adopt(spearedPlan)) return false;

            // Check for sausages carried on top of the speared sausage.
            PlanCarry(speared.x1, speared.y1, speared.z, plan);
            PlanCarry(speared.x2, speared.y2, speared.z, plan);
        } else {
            // If the speared sausage cannot move, we can salvage by unspearing, but only if we're moving exactly backwards.
            if (plan.dir != _stephen.dir) return false;
        }
        plan.AddFork();
    } else {
        // If we're not speared, we check the fork's movement directly.
        PlannedMove forkPlan { plan.dir };
        if (PlanMoveSideways(_stephen.forkX, _stephen.forkY, _stephen.forkZ, forkPlan)) {
            // The fork can move -- fold it into the main plan.
            if (!plan.Adopt(forkPlan)) return false;
        } else {
            // If the fork can't move, we can salvage by spearing, but only if we're moving exactly forwards.
            if (plan.dir != Inverse(_stephen.dir)) return false;
        }
        plan.AddFork();
    }

    PlannedMove carryPlan { plan.dir };
    carryPlan.AddSausage(spearedNo, false);
    carryPlan.AddStephen();
    PlanCarry(_stephen.x, _stephen.y, _stephen.z, carryPlan);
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
            plan.AddSausage(i, true);
            return PlanMoveSideways(sausage.x1, sausage.y1, sausage.z, plan) &&
                   PlanMoveSideways(sausage.x2, sausage.y2, sausage.z, plan);
        }
    }

    PlanCarry(x, y, z, plan); // After we've pushed all the sausages (including recursion) so the sausages ahead of us are already flagged.

    return true; // Empty space
}

bool Level3::PlanHatRotation(s8 x, s8 y, s8 z, PlannedMove& plan) const {
    // TODO: AAAAAAAAAAAAH
    // I think we can re-use the fork rotation code and/or move it here?
    // And we should also do the same carry/push plan we have below.
    return true;
}

bool Level3::PlanCarry(s8 x, s8 y, s8 z, PlannedMove& plan) const {
    // We are analyzing the cell above the requested one.
    z++;

    s8 sausageNo = GetSausage(x, y, z + 1);
    if (sausageNo == -1) return false;
    if (plan.MoveSausage(sausageNo)) return false;

    // TODO: We need to check for double-moves here. Sigh.

    PlannedMove carryPlan { plan.dir };
    // If the carry fails that just means the plan wasn't changed.
    if (!PlanMoveSideways(x, y, z, carryPlan)) return false;

    // Adopt the carried sausage (and anything it pushed) in the original plan.
    plan.Adopt(carryPlan);
    plan.AddSausage(sausageNo, false); // Carried sausages do not roll
    return true;
}

/*
bool Level3::PlanCarry(PlannedMove& plan) const {
    // This is quite complex. My initial thought was to build up a vertically carried load,
    // then translate it, but it's not that simple.
    // This is because a stack which moves could push into *another stack*, which would also need to carry.
    // I mean... we could do that. I just worry that we're not being careful enough.

    // I'm basically picturing that we go 'sausage by sausage', but I don't know if a DFS is safe for this.
    // For example, a carried sausage might report that its other end isn't moving, but then (later) report that it is.

    // Ok. What's the simple version of this? It's just "no follow-on motion". Assume that once we're carrying everything, the other objects are static.
    // That... will cause issues eventually.
    // Hmm. Does a BFS model this properly? Or do we really need the full loop?

    // How well does the layer-by-layer idea work?
    // I think it simplifies the problem (at least a little bit), because it says "there are no carried sausages".
    // Each sausage is just itself -- it's either supported by a moving sausage, a rolling sausage, a wall, etc.
    // As such, we can argue about it entirely.
    // Then, we can deal with pushing... probably. Might be simplest to flag any pushed sausages as we go.


    // We are going through this carry layer by layer. This allows us to think about each sausage individually, 
    for (s8 z = 0; z < 16; z++) {
        bool foundAnySausagesAtZ = false;
        for (s8 i = 0; i < _sausages.Size(); i++) {
            Sausage sausage = _sausages[i];
            if (sausage.z != z) continue;
            foundAnySausagesAtZ = true;

            // If either support on the sausage is a wall, it won't move.
            if (IsWall(sausage.x1, sausage.y1, sausage.z - 1)) continue;
            if (IsWall(sausage.x2, sausage.y2, sausage.z - 1)) continue;

            // If either support is a non-moving sausage, we also don't move.
            s8 sausageNo1 = GetSausage(sausage.x1, sausage.y1, sausage.z - 1);
            if (sausageNo1 != -1 && !plan.MoveSausage(sausageNo1)) continue;
            s8 sausageNo2 = GetSausage(sausage.x2, sausage.y2, sausage.z - 1);
            if (sausageNo2 != -1 && !plan.MoveSausage(sausageNo2)) continue;

            // If either support is a *moving* sausage, we *do* move.
            if (sausageNo1 != -1 && plan.MoveSausage(sausageNo1)) plan.AddSausage(i, false);
            else if (sausageNo2 != -1 && plan.MoveSausage(sausageNo2)) plan.AddSausage(i, false);

            // Then, we check to see if this sausage is pushing another sausage.
            // 1. We're pushing a sausage that was already scanned -> If it's in the move plan, it continues to move rigidly.
            // 2. We're pushing a sausage that wasn't already scanned -> We will correct that (I hope) when we evaluate it.
        }

        if (!foundAnySausagesAtZ) break;

        // Then, check to see if any of these sausages are pushing 
    }
}
*/

/* Here's what the AI came up with for "find the supported set":
u64 Level3::MovingLoad(s8 base) const {
    if (base == -1) return 0;
    u64 mask = (1ull << base);
    for (bool grew = true; grew; ) {
        grew = false;
        for (int i = 0; i < _sausages.Size(); i++) {
            if (mask & (1ull << i)) continue;
            const Sausage& s = _sausages[i];
            s8 belowA = GetSausage(s.x1, s.y1, s.z - 1), belowB = GetSausage(s.x2, s.y2, s.z - 1);
            bool onLoad = (belowA != -1 && (mask & (1ull << belowA))) || (belowB != -1 && (mask & (1ull << belowB)));
            if (!onLoad || AnchoredAt(s.x1, s.y1, s.z, (s8)i, mask) || AnchoredAt(s.x2, s.y2, s.z, (s8)i, mask)) continue;
            mask |= (1ull << i);
            grew = true;
        }
    }
    return mask;
}

bool Level3::AnchoredAt(s8 x, s8 y, s8 z, s8 self, u64 moving) const {
    if (z < 0 || IsWall(x, y, z)) return false;
    if (z == 0 ? CanWalkOnto(x, y, 0) : IsWall(x, y, z - 1)) return true;
    s8 below = GetSausage(x, y, z - 1);
    return below != -1 && below != self && !(moving & (1ull << below));
}
*/

void Level3::EnactPlan(const PlannedMove& plan) {
    for (u8 i = 0; i < NUM_SAUSAGES; i++) {
        if (plan.MoveSausage(i)) {
            Sausage sausage = _sausages[i];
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
                // TODO: This is my chance to nix the Rolled flag!
                sausage.flags ^= Sausage::Flags::Rolled;
            }

            // TODO: Cooking happens here? Maybe?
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