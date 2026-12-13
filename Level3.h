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
            assert(sausageNo != -1);
            sausagesToMove |= (1ull << sausageNo);
            if (roll) sausagesToRoll |= (1ull << sausageNo);
        }
        inline bool MoveSausage(s8 sausageNo) const {
            assert(sausageNo != -1);
            return (sausagesToMove & (1ull << sausageNo)) != 0;
        }
        inline bool RollSausage(s8 sausageNo) const {
            assert(sausageNo != -1);
            return (sausagesToRoll & (1ull << sausageNo)) != 0;
        }
        inline void AddFork() { moveFork = true; }
        inline void AddStephen() { moveStephen = true; }
        void Adopt(const PlannedMove& other) {
            assert(dir == other.dir);
            sausagesToMove |= other.sausagesToMove;
            sausagesToRoll |= other.sausagesToRoll;
            moveFork = moveFork || other.moveFork;
            moveStephen = moveStephen || other.moveStephen;
        }

        Direction dir = Direction::None;
        s8 dx = 0;
        s8 dy = 0;
        s8 dz = 0;
        u64 sausagesToMove = 0;
        u64 sausagesToRoll = 0;
        bool moveFork = false;
        bool moveStephen = false;
        bool canCarry = true; // TODO: This feels like a hack, since it's just for one case right now.
    };

    // Top-level helpers for the various types of motion, called directly from Move()
    [[nodiscard]] bool HandleLadderMotion(Direction dir, bool& handled);
    [[nodiscard]] bool HandleRotation(Direction dir, bool& handled);
    [[nodiscard]] bool HandleSausageRotation(s8 z, bool clockwise, bool& rotated);
    [[nodiscard]] bool HandleLogRolling(Direction dir, bool& handled);
    [[nodiscard]] bool HandleStepMotion(Direction dir, bool& handled);
    [[nodiscard]] bool Settle();

    // plan stuff
    [[nodiscard]] bool PlanStepMotion(PlannedMove& plan) const;
    [[nodiscard]] bool PlanMoveUpwards(s8 x, s8 y, s8 z, PlannedMove& plan) const;
    [[nodiscard]] bool PlanMoveSideways(s8 x, s8 y, s8 z, PlannedMove& plan) const;
    void PlanCarry(s8 x, s8 y, s8 z, PlannedMove& plan) const;
    [[nodiscard]] bool EnactPlan(const PlannedMove& plan);

    // should go in leveldata maybe. 'bool' functions feel very level-coded.
    [[nodiscard]] bool CookSausage(Sausage& sausage) const;
    [[nodiscard]] bool GrabFork();
};