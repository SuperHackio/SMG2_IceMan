#pragma once

#include "Game/LiveActor/LiveActor.h"
#include "Game/LiveActor/ModelObj.h"
#include "Game/Util/Array.h"

class Meramera;
class ThrowingIce;
class CameraTargetDemoActor;
class SpinningBox;
class FixedPosition;
class IceManShockWave;

struct IceManSwitch {
public:
	s32 mHealth;
	StageSwitchCtrl* mSwitch;
	bool mDeactivateAfter;
};


class IceMan : public LiveActor {
public:
	IceMan(const char*);

	virtual void init(const JMapInfoIter&);
	virtual void initAfterPlacement();
	virtual void kill();
	virtual void control();
	virtual void calcAndSetBaseMtx();
	virtual void attackSensor(HitSensor* pSender, HitSensor* pReceiver);
	virtual bool receiveMsgEnemyAttack(u32 msg, HitSensor* pSender, HitSensor* pReceiver);

	ThrowingIce* getDeadIce(s32 offset = 0);
	void killAllIce();
	bool trySummonIceBox(const TVec3f& rPosition);
	void killAllIceBox();
	bool isAllMerameraDead() const;

	void turnToPlayer(f32 speed = 5.0f);
	void decHealth();
	void iceBreakCallback(ThrowingIce* pActor);


	void exeSearch();
	void exeThrow();
	void exeThrow2();
	void exeSlam();
	void exePunch();
	void exePunchSuccess();
	void exeDemoPowerUp();
	void exeDemoDown();



	TVec3f mFrontVec;
	TVec3f mUpVec;
	TVec3f mFrontVecInit;
	MR::Vector< MR::AssignableArray< ThrowingIce* > > mIce;
	MR::Vector< MR::AssignableArray< SpinningBox* > > mIceBox;
	MR::Vector< MR::AssignableArray< Meramera* > > mMeramera;
	MR::Vector< MR::AssignableArray< IceManSwitch* > > mSwitches;
	IceManShockWave* mShockWave;
	ThrowingIce* mHandLIce;
	ThrowingIce* mHandRIce;
	FixedPosition* mHandL;
	FixedPosition* mHandR;
	LiveActor* mBreakModel;
	s32 mHealth; // Counts down to death
	s32 mMerameraHealth; // Health value to determine when the mera mera activate
	s32 mThrownInARow;
	s32 mStarId;
	bool mRotate;
	bool mIsBgmStarted;
	bool mIsBgmStarted2;
};

class IceManShockWave : public ModelObj {
public:
	IceManShockWave(const char*);

	virtual void appear();
	virtual void control();
	virtual void attackSensor(HitSensor*, HitSensor*);

	IceMan* mOwner;
};


namespace MR {
	void initMarioResourceIce2(const JMapInfoIter& rIter);
}