#pragma once
#include "LevelData.h"
#include "State.h"

class Level3 : public LevelData {
public:
    using LevelData::LevelData; // Inherit the constructor

    State GetState(bool sort = true) const;
    void SetState(const State& state);

    bool Move(Direction dir);
    bool (*heuristic)(const Level3*, u32 depth) = nullptr;

private:
    struct PlannedMove {
        PlannedMove(Direction dir_) : dir(dir_) {
            if (dir_ == Up)     dy = -1;
            if (dir_ == Down)   dy = +1;
            if (dir_ == Left)   dx = -1;
            if (dir_ == Right)  dx = +1;
            if (dir_ == Crouch) dz = -1;
            if (dir_ == Jump)   dz = +1;
        }
        inline void AddSausage(s8 sausageNo, bool roll) {
            if (sausageNo == -1) return;
            sausagesToMove |= (1ull << sausageNo);
            if (roll) sausagesToRoll |= (1ull << sausageNo);
        }
        inline bool MoveSausage(s8 sausageNo) const {
            return (sausagesToMove & (1ull << sausageNo)) != 0;
        }
        inline bool RollSausage(s8 sausageNo) const {
            return (sausagesToRoll & (1ull << sausageNo)) != 0;
        }
        inline void AddFork() { moveFork = true; }
        inline void AddStephen() { moveStephen = true; }
        bool Adopt(const PlannedMove& other) {
            if (dir != other.dir) return false;
            sausagesToMove |= other.sausagesToMove;
            sausagesToRoll |= other.sausagesToRoll;
            moveFork = moveFork || other.moveFork;
            moveStephen = moveStephen || other.moveStephen;

            return true;
        }

        Direction dir = Direction::None;
        s8 dx = 0;
        s8 dy = 0;
        s8 dz = 0;
        u64 sausagesToMove = 0;
        u64 sausagesToRoll = 0;
        // TODO: Maybe bitflags if I get a lot of these
        bool moveFork = false;
        bool moveStephen = false;
    };

    // Top-level helpers for the various types of motion, called directly from Move()
    bool HandleLadderMotion(Direction dir, bool& handled);
    bool HandleRotation(Direction dir, bool& handled);
    bool HandleLogRolling(Direction dir, bool& handled);
    bool HandleSpearedMotion(Direction dir, bool& handled);
    bool HandleStepMotion(Direction dir, bool& handled);
    void HandleForkReconnect();
    bool HandleBurnedStep(Direction dir, bool& handled);

    // plan stuff
    bool PlanMoveUpwards(s8 x, s8 y, s8 z, PlannedMove& plan) const;
    bool PlanMoveSideways(s8 x, s8 y, s8 z, PlannedMove& plan) const;
    bool PlanHatRotation(s8 x, s8 y, s8 z, PlannedMove& plan) const;
    void EnactPlan(const PlannedMove& plan);

    // other, probably should live in the base class
    s8 GetSpearedSausage();
};