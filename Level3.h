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
        // The type of motion applied to a sausage.
        enum Motion : u8 {
            Still   = 0x00,
            Carried = 0x01,
            Lifted  = 0x02,
            Rolled  = 0x04,
            Slid    = 0x08,
            Speared = 0x10,
        };

        PlannedMove(Direction dir_) : dir(dir_) {
            if (dir_ == Up)     dy = -1;
            if (dir_ == Down)   dy = +1;
            if (dir_ == Left)   dx = -1;
            if (dir_ == Right)  dx = +1;
            if (dir_ == Crouch) dz = -1;
            if (dir_ == Jump)   dz = +1;
        }
        inline void AddSausage(s8 sausageNo, Motion motion) {
            assert(sausageNo != -1);
            assert(motion != Motion::Still);
            sausages[sausageNo] |= motion;
        }
        inline bool MoveSausage(s8 sausageNo) const {
            assert(sausageNo != -1);
            return sausages[sausageNo] != Motion::Still;
        }
        inline bool RollSausage(s8 sausageNo) const {
            assert(sausageNo != -1);
            const u8 CannotRoll = Motion::Carried | Motion::Speared;
            if (sausages[sausageNo] & CannotRoll) return false;
            return (sausages[sausageNo] & Motion::Rolled);
        }
        inline void AddFork() { moveFork = true; }
        inline void AddStephen() { moveStephen = true; }
        void Adopt(const PlannedMove& other) {
            assert(dir == other.dir);
            for (u8 i = 0; i < NUM_SAUSAGES; i++) sausages[i] |= other.sausages[i];
            moveFork = moveFork || other.moveFork;
            moveStephen = moveStephen || other.moveStephen;
        }

        Direction dir = Direction::None;
        s8 dx = 0;
        s8 dy = 0;
        s8 dz = 0;
        u8 sausages[NUM_SAUSAGES] = {};
        bool moveFork = false;
        bool moveStephen = false;
        bool canCarry = true; // TODO: This feels like a hack. I'm using it for 'rotation' moves.
    };

    using Motion = PlannedMove::Motion; // In Level3 (not PlannedMove) for simplicity

    // Top-level helpers for the various types of motion, called directly from Move()
    [[nodiscard]] bool HandleLadderMotion(Direction dir, bool& handled);
    [[nodiscard]] bool HandleRotation(Direction dir, bool& handled);
    [[nodiscard]] bool HandleSausageRotation(s8 z, bool clockwise, bool& rotated);
    [[nodiscard]] bool HandleLogRolling(Direction dir, bool& handled);
    [[nodiscard]] bool HandleStepMotion(Direction dir, bool& handled);
    [[nodiscard]] bool Settle();

    // Plan various moves (without enacting them). False means the move is not possible (blocked), not a burn.
    [[nodiscard]] bool PlanStepMotion(PlannedMove& plan) const;
    [[nodiscard]] bool PlanMoveUpwards(s8 x, s8 y, s8 z, PlannedMove& plan) const;
    [[nodiscard]] bool PlanMoveSideways(s8 x, s8 y, s8 z, PlannedMove& plan) const;
    void PlanCarry(s8 x, s8 y, s8 z, PlannedMove& plan) const;

    // Here, 'false' means we burned a sausage.
    [[nodiscard]] bool EnactPlan(const PlannedMove& plan);

    // misc stuff
    [[nodiscard]] bool CookSausage(Sausage& sausage) const;
    [[nodiscard]] bool GrabFork();
};