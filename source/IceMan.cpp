#include "IceMan.h"

#include "Game/Enemy/Meramera.h"
#include "Game/Scene/StageDataHolder.h"
#include "Game/Util/FixedPosition.h"
#include "Game/Util.h"

#include "Game/Demo/DemoFunction.h"

#include "Game/MapObj/SpinningBox.h"
#include "Game/Enemy/MoguStone.h"
#include "PinchBgm.h"

namespace NrvIceMan {
    FULL_NERVE(NrvSearch, IceMan, Search);
    FULL_NERVE(NrvThrow, IceMan, Throw);
    FULL_NERVE(NrvThrow2, IceMan, Throw2);
    FULL_NERVE(NrvSlam, IceMan, Slam);
    FULL_NERVE(NrvPunch, IceMan, Punch);
    FULL_NERVE(NrvPunchSuccess, IceMan, PunchSuccess);
    FULL_NERVE(NrvDemoPowerUp, IceMan, DemoPowerUp);
    FULL_NERVE(NrvDemoPowerUp2, IceMan, DemoPowerUp);
    FULL_NERVE(NrvDemoDown, IceMan, DemoDown);
}

namespace {
    void throwIce(ThrowingIce* pIce, TVec3f& rStartPos, TVec3f& rGravity, f32 velscale) {
        TVec3f v11(*MR::getPlayerVelocity());
        v11.scale(velscale);
        TVec3f v12(*MR::getPlayerCenterPos());
        v12.add(v11);
        pIce->emitArc(rStartPos, v12, -5.0f, rGravity);
    }


    // I mostly copied this from my Bouldergiest EX module

    inline void getPosInRange(TVec3f* result, f32 radiusInner, f32 radiusOuter, f32 degree)
    {
        f32 D = degree; // Extremely convinient
        f32 R = radiusInner + ((radiusOuter - radiusInner) * MR::getRandom());

        // TODO: Replace this with a Rotation-Enabled version?
        result->set(R * MR::cosDegree(D), 0.0f, R * MR::sinDegree(D));
    }
}

#define ICE_MAN_HOLD_THROW(HandIceVar, appearFrame, throwFrame, velscale)\
if (MR::isStep(this, appearFrame) && HandIceVar != nullptr)\
    HandIceVar->appear();\
\
if (MR::isStep(this, throwFrame) && HandIceVar != nullptr) {\
    throwIce(HandIceVar, HandIceVar->mTranslation, mGravity, velscale);\
    HandIceVar = nullptr;\
    MR::startActionSound(this, "BmThrow", -1, -1, -1);\
}

#define PINCH_BGM mIsBgmStarted ? "BGM_PINCH_02" : "BGM_PINCH_01"

IceMan::IceMan(const char* pName) : LiveActor(pName) {
    mFrontVec.zero();
    mUpVec.zero();
    mBreakModel = nullptr;
    mHealth = 3;
    mMerameraHealth = 1;
    mRotate = true;

    mHandL = nullptr;
    mHandR = nullptr;
    mHandLIce = nullptr;
    mHandRIce = nullptr;
    mThrownInARow = 0;
    mStarId = -1;
    mIsBgmStarted = false;
    mIsBgmStarted2 = false;
}

void IceMan::init(const JMapInfoIter& rIter) {
    MR::processInitFunction(this, rIter, false);

    MR::calcUpVec(&mUpVec, this);
    MR::calcFrontVec(&mFrontVec, this);
    mFrontVecInit.set(mFrontVec);
    initNerve(&NrvIceMan::NrvSearch::sInstance, 0);

    MR::getJMapInfoArg0NoInit(rIter, &mStarId);
    if (mStarId > 0)
        MR::declarePowerStar(this, mStarId);
    MR::getJMapInfoArg7NoInit(rIter, &mRotate);

    s32 ChildObjNum = MR::getChildObjNum(rIter);
    s32 MerameraNum = 0;
    s32 SwitchNum = 0;
    s32 IceBoxNum = 0;
    for (s32 i = 0; i < ChildObjNum; i++) {
        const char* pName;
        MR::getChildObjName(&pName, rIter, i);
        if (MR::isEqualString(pName, "IceManSwitch"))
            SwitchNum++;

        if (MR::isEqualString(pName, "Meramera") || MR::isEqualString(pName, "IceMeramera"))
            MerameraNum++;

        if (MR::isEqualString(pName, "IceBox") || MR::isEqualString(pName, "SpinningBox"))
            IceBoxNum++;
    }
    mMeramera.init(MerameraNum);
    mSwitches.init(SwitchNum);
    mIceBox.init(IceBoxNum);
    for (s32 i = 0; i < ChildObjNum; i++) {
        const char* pName;
        MR::getChildObjName(&pName, rIter, i);
        if (MR::isEqualString(pName, "IceManSwitch")) {
            const JMapInfoIter& iterchild = MR::getStageDataHolder()->findPlacedStageDataHolder(rIter)->getChildObjInfoFromDataIndex(rIter, i);
            IceManSwitch* s = new IceManSwitch();
            MR::getJMapInfoArg0NoInit(iterchild, &s->mHealth);
            MR::getJMapInfoArg1NoInit(iterchild, &s->mDeactivateAfter);
            s->mSwitch = MR::createStageSwitchCtrl(nullptr, iterchild);
            mSwitches.push_back(s);
#if DEBUG
            OSReport("Initialized IceManSwitch(%d, %s, %s, %s)\n", s->mHealth, s->mDeactivateAfter ? "true" : "false", s->mSwitch->isValidSwitchA() ? "true" : "false", s->mSwitch->isValidSwitchB() ? "true" : "false");
#endif
        }

        if (MR::isEqualString(pName, "Meramera") || MR::isEqualString(pName, "IceMeramera")) {
            Meramera* cur = new Meramera("ƒƒ‰ƒƒ‰");
            MR::initChildObj(cur, rIter, i);
            cur->makeActorDead();
            MR::tryRegisterDemoCast(cur, rIter);
            mMeramera.push_back(cur);
        }

        if (MR::isEqualString(pName, "IceBox") || MR::isEqualString(pName, "SpinningBox")) {
            SpinningBox* cur = new SpinningBox("IceManBox");
            MR::initChildObj(cur, rIter, i);
            cur->makeActorDead();
            mIceBox.push_back(cur);
        }
    }
    

    mHandL = new FixedPosition(this, "HandL", TVec3f(60.0f, 0.0f, 0.0f), TVec3f(0.0f, 0.0f, 0.0f));
    mHandR = new FixedPosition(this, "HandR", TVec3f(60.0f, 0.0f, 0.0f), TVec3f(0.0f, 0.0f, 0.0f));

    mIce.init(10);
    for (s32 i = 0; i < mIce.capacity(); i++) {
        ThrowingIce* newIce = new ThrowingIce("“Š±—p‚Ì•X", "IceManIce", ACTMES_ENEMY_ATTACK_FREEZE);
        newIce->initWithoutIter();
        //MR::FunctorV1M<IceMan*, void (IceMan::*)(ThrowingIce*), ThrowingIce*> callback = MR::Functor(this, &iceBreakCallback, (ThrowingIce*)nullptr);
        //newIce->setBreakCallback(callback);
        //((MR::FunctorV1M<IceMan*, void (IceMan::*)(ThrowingIce*), ThrowingIce*>*)newIce->mBreakCallback)->mArg0 = newIce; // This actually works, but assignment above doesn't...
        mIce.push_back(newIce);
        MR::tryRegisterDemoCast(newIce, rIter);
    }
    
    mShockWave = new IceManShockWave("IceManShock");
    mShockWave->mOwner = this;
    mShockWave->initWithoutIter();
    mShockWave->mRotation.set(mRotation);
    mShockWave->makeActorDead();

    mBreakModel = new ModelObj("‰ó‚êƒ‚ƒfƒ‹", "IceManBreak", nullptr, MR::CategoryList_Auto, MR::CategoryList_Auto, MR::CategoryList_Auto, false);
    mBreakModel->initWithoutIter();
    mBreakModel->mScale.set(mScale);
    mBreakModel->makeActorDead();
    MR::tryRegisterDemoCast(mBreakModel, rIter);

    makeActorAppeared();

    MR::calcGravity(this);
    MR::startAction(this, "Wait");
    MR::tryEmitEffect(this, "BodyEmit");

    if (HitSensor* pPushSensor = getSensor("PunchPush")) {
        MR::invalidateHitSensor(pPushSensor);
    }

    if (MR::tryRegisterDemoCast(this, rIter)) {

    }
}

void IceMan::initAfterPlacement() {
    for (s32 i = 0; i < mSwitches.size(); i++) {
        IceManSwitch* sw = mSwitches[i];
        // If this switch is equal to the starting health
        if (sw->mHealth == mHealth) {
            if (sw->mSwitch->isValidSwitchA())
                sw->mSwitch->onSwitchA();
            if (sw->mSwitch->isValidSwitchB())
                sw->mSwitch->offSwitchB();
        }
        else {
            if (sw->mSwitch->isValidSwitchA())
                sw->mSwitch->offSwitchA();
            if (sw->mSwitch->isValidSwitchB())
                sw->mSwitch->onSwitchB();
        }
    }
}

void IceMan::kill() {
    LiveActor::kill();

    MR::startActionSound(this, "BmDead", -1, -1, -1);
    mBreakModel->appear();
    MR::resetPosition(mBreakModel, mTranslation);
    MR::startAction(mBreakModel, "Break");
    if (mStarId > 0) {
        MR::requestAppearPowerStar(this, mStarId, mTranslation);
    }
    MR::requestMovementOn(mBreakModel);
}

void IceMan::control() {
    if (MR::isValidSwitchB(this) && !MR::isOnSwitchB(this) && isAllMerameraDead())
        MR::onSwitchB(this);

    NameObj* demoexe = (NameObj*)DemoFunction::findDemoExecutor(this);
    if (demoexe != nullptr && MR::isDemoActive(demoexe->mName)) {
        MR::startSystemLevelSE("SE_DM_LV_MUTE_BGM", -1, -1);
        if (MR::isDemoPartLastStep("ƒJƒƒ‰Šñ‚é")) {
            // MR::playLevelMarioPinchBGM(_120);
            PinchBGM::startPinchBGM(PINCH_BGM, mIsBgmStarted);
            mIsBgmStarted = true;
            mIsBgmStarted2 = true;
        }
    }
    else if (!isNerve(&NrvIceMan::NrvDemoDown::sInstance) && MR::isNearPlayer(this, 5000.0f) && mIsBgmStarted2) {
        // MR::playLevelMarioPinchBGM(_120);
        PinchBGM::startPinchBGM(PINCH_BGM, mIsBgmStarted);
        mIsBgmStarted = true;
    }
}

void IceMan::calcAndSetBaseMtx() {
    TPos3f v3;
    MR::makeMtxUpFrontPos(&v3, mUpVec, mFrontVec, mTranslation);
    MR::setBaseTRMtx(this, v3);

    if (isNerve(&NrvIceMan::NrvThrow::sInstance) && mHandRIce != nullptr) {
        mHandR->calc();
        mHandR->copyTrans(&mHandRIce->mTranslation);
    }

    if (isNerve(&NrvIceMan::NrvThrow2::sInstance)) {
        if (mHandRIce != nullptr) {
            mHandR->calc();
            mHandR->copyTrans(&mHandRIce->mTranslation);
        }
        if (mHandLIce != nullptr) {
            mHandL->calc();
            mHandL->copyTrans(&mHandLIce->mTranslation);
        }
    }
}

void IceMan::attackSensor(HitSensor* pSender, HitSensor* pReceiver) {
    if (MR::isSensorEnemy(pSender) && !isNerve(&NrvIceMan::NrvPunchSuccess::sInstance))
        if (!MR::sendMsgEnemyAttackFreeze(pReceiver, pSender)) {
            MR::sendMsgPush(pReceiver, pSender);
        }
        else if (isNerve(&NrvIceMan::NrvPunch::sInstance)) {
            setNerve(&NrvIceMan::NrvPunchSuccess::sInstance);
        }
    if (MR::isSensorPush(pSender) && MR::isSensorPlayer(pReceiver))
        MR::sendMsgPush(pReceiver, pSender);
}

bool IceMan::receiveMsgEnemyAttack(u32 msg, HitSensor* pSender, HitSensor* pReceiver) {
    if (MR::isMsgToEnemyAttackBlow(msg)) {
        decHealth();
        return true;
    }
    return false;
}

ThrowingIce* IceMan::getDeadIce(s32 offset) {
    for (s32 i = 0; i < mIce.size(); i++) {
        if (MR::isDead(mIce[i]) && offset-- <= 0)
            return mIce[i];
    }
    return nullptr;
}

void IceMan::killAllIce() {
    for (s32 i = 0; i < mIce.size(); i++) {
        if (MR::isDead(mIce[i]))
            continue;
        mIce[i]->kill();
    }
}

bool IceMan::trySummonIceBox(const TVec3f& rPosition) {
    for (s32 i = 0; i < mIceBox.size(); i++) {
        if (!MR::isDead(mIceBox[i]))
            continue;

        mIceBox[i]->mInitPosition = rPosition;
        MR::resetPosition(mIceBox[i], mIceBox[i]->mInitPosition);
        mIceBox[i]->appear();
        MR::startActionSound(mIceBox[i], "OjSpinBoxAppear", -1, -1, -1);
        MR::tryEmitEffect(mIceBox[i], "Appear");
        return true;
    }
    return false;
}

void IceMan::killAllIceBox() {
    for (s32 i = 0; i < mIceBox.size(); i++) {
        if (MR::isDead(mIceBox[i]))
            continue;
        mIceBox[i]->kill();
    }
}

bool IceMan::isAllMerameraDead() const {
    for (s32 i = 0; i < mMeramera.size(); i++) {
        if (!MR::isDead(mMeramera[i]))
            return false;
    }
    return true;
}


void IceMan::turnToPlayer(f32 speed) {
    if (mRotate)
        MR::turnDirectionToPlayerDegree(this, &mFrontVec, speed);
}

void IceMan::decHealth() {
    for (s32 i = 0; i < mSwitches.size(); i++) {
        IceManSwitch* sw = mSwitches[i];
        // If this switch is equal to the starting health
        if (sw->mHealth == mHealth) {
            if (sw->mDeactivateAfter) {
                if (sw->mSwitch->isValidSwitchA())
                    sw->mSwitch->offSwitchA();
                if (sw->mSwitch->isValidSwitchB())
                    sw->mSwitch->onSwitchB();
            }
        }
    }

    mHealth--;
    mThrownInARow = 0;
    if (mHandLIce != nullptr) {
        mHandLIce->kill();
        mHandLIce = nullptr;
    }
    if (mHandRIce != nullptr) {
        mHandRIce->kill();
        mHandRIce = nullptr;
    }

    killAllIceBox();

    if (mHealth == 0) {
        setNerve(&NrvIceMan::NrvDemoDown::sInstance);
    }
    else if (mHealth <= mMerameraHealth) {
        setNerve(&NrvIceMan::NrvDemoPowerUp2::sInstance);
    }
    else {
        setNerve(&NrvIceMan::NrvDemoPowerUp::sInstance);
    }
}

void IceMan::iceBreakCallback(ThrowingIce* pActor) {
    trySummonIceBox(pActor->mTranslation);
}


void IceMan::exeSearch() {
    if (MR::isFirstStep(this)) {
        MR::startAction(this, "Wait");
    }

    turnToPlayer();

    if (!MR::isOnSwitchA(this))
        return;

    if (MR::calcDistanceToPlayer(this) > 1500.0f) {
        if (mThrownInARow >= 3) {
            if (MR::isLessStep(this, 120))
                return;
            mThrownInARow = 0;
        }
        setNerve(mHealth == 1 ? (const Nerve*)&NrvIceMan::NrvThrow2::sInstance : (const Nerve*)&NrvIceMan::NrvThrow::sInstance);
    }
    else if (MR::calcDistanceToPlayer(this) > 600.0f) {
        if (mThrownInARow < 2) {
            setNerve(mHealth == 1 ? (const Nerve*)&NrvIceMan::NrvThrow2::sInstance : (const Nerve*)&NrvIceMan::NrvThrow::sInstance);
        }
        else {
            mThrownInARow = 0;
            setNerve(&NrvIceMan::NrvSlam::sInstance);
        }
    }
    else {
        mThrownInARow = 0;
        setNerve(&NrvIceMan::NrvPunch::sInstance);
    }
}

void IceMan::exeThrow() {
    if (MR::isFirstStep(this)) {
        MR::startAction(this, "Throw");
        mThrownInARow++;

        mHandRIce = getDeadIce();
    }
    turnToPlayer();

    ICE_MAN_HOLD_THROW(mHandRIce, 15, 30, 35.0f);

    if (MR::isActionEnd(this))
        setNerve(&NrvIceMan::NrvSearch::sInstance);
}

void IceMan::exeThrow2() {
    if (MR::isFirstStep(this)) {
        MR::startAction(this, "ThrowDouble");
        mThrownInARow++;

        mHandRIce = getDeadIce();
        mHandLIce = getDeadIce(1);
    }
    turnToPlayer();

    ICE_MAN_HOLD_THROW(mHandRIce, 12, 24, 70.0f);
    ICE_MAN_HOLD_THROW(mHandLIce, 40, 60, 70.0f);

    if (MR::isActionEnd(this))
        setNerve(&NrvIceMan::NrvSearch::sInstance);
}

void IceMan::exeSlam() {
    if (MR::isFirstStep(this)) {
        MR::startAction(this, "Shockwave");
    }
    turnToPlayer(10.0f);
    if (MR::isStep(this, 126/2 + 5)) {
        mShockWave->mTranslation.set(mTranslation);
        mShockWave->mRotation.set(mRotation);
        mShockWave->appear();
    }
    if (MR::isActionEnd(this))
        setNerve(&NrvIceMan::NrvSearch::sInstance);
}

void IceMan::exePunch() {
    if (MR::isFirstStep(this)) {
        MR::startAction(this, "Attack");
    }
    turnToPlayer();
    if (MR::isActionEnd(this))
        setNerve(&NrvIceMan::NrvSearch::sInstance);
}

void IceMan::exePunchSuccess() {
    if (getSensor("PunchPush") == nullptr) {
        setNerve(&NrvIceMan::NrvSearch::sInstance);
        return;
    }

    const f32 StartRadius = 300.0f;
    const f32 EndRadius = 2200.0f;
    const s32 StepCount = 70;

    if (MR::isFirstStep(this)) {
        MR::setSensorRadius(this, "PunchPush", StartRadius);
        MR::validateHitSensor(this, "PunchPush");
        MR::invalidateClipping(this);
    }

    turnToPlayer();
    f32 Radius = MR::calcNerveEaseOutValue(this, StepCount, StartRadius, EndRadius);
    MR::setSensorRadius(this, "PunchPush", Radius);

    if (MR::isGreaterEqualStep(this, StepCount)) {
        MR::invalidateHitSensor(this, "PunchPush");
        MR::validateClipping(this);
        setNerve(&NrvIceMan::NrvSearch::sInstance);
    }
}

void IceMan::exeDemoPowerUp() {
    if (MR::isFirstStep(this)) {
        if (mHealth == mMerameraHealth)
            MR::tryStartDemoRegisteredMarioPuppetable(this, "“{‚èƒfƒ‚");
        MR::startAction(this, "Damage");
        MR::startActionSound(this, "BmDamage", -1, -1, -1);
    }

    if (mRotate && MR::isDemoCast(this, nullptr) && MR::isDemoActiveRegistered(this))
        mFrontVec.set(mFrontVecInit);

    if (MR::isDemoCast(this, nullptr) && MR::isDemoActiveRegistered(this) && MR::isDemoPartActive("“{‚èƒfƒ‚")) {
        if (MR::isDemoPartStep("“{‚èƒfƒ‚", 60)) {
            if (mHealth <= mMerameraHealth) {
                for (s32 i = 0; i < mMeramera.size(); i++) {
                    if (MR::isDead(mMeramera[i])) {
                        mMeramera[i]->resetAppear();
                        mMeramera[i]->makeActorAppeared();
                    }
                }
                if (MR::isValidSwitchB(this))
                    MR::offSwitchB(this);
            }

            for (s32 i = 0; i < mSwitches.size(); i++) {
                IceManSwitch* sw = mSwitches[i];
                // If this switch is equal to the starting health
                if (sw->mHealth == mHealth) {

                    if (sw->mSwitch->isValidSwitchA())
                        sw->mSwitch->onSwitchA();
                    if (sw->mSwitch->isValidSwitchB())
                        sw->mSwitch->offSwitchB();
                }
            }
            MR::startAction(this, "Normal");
            setNerve(&NrvIceMan::NrvSearch::sInstance);
        }
    }
    else {
        if (MR::isActionEnd(this)) {
            MR::startAction(this, "Normal");
            setNerve(&NrvIceMan::NrvSearch::sInstance);

            if (mHealth <= mMerameraHealth) {
                for (s32 i = 0; i < mMeramera.size(); i++) {
                    if (MR::isDead(mMeramera[i])) {
                        mMeramera[i]->resetAppear();
                        mMeramera[i]->makeActorAppeared();
                    }
                }
                if (MR::isValidSwitchB(this))
                    MR::offSwitchB(this);
            }

            for (s32 i = 0; i < mSwitches.size(); i++) {
                IceManSwitch* sw = mSwitches[i];
                // If this switch is equal to the starting health
                if (sw->mHealth == mHealth) {

                    if (sw->mSwitch->isValidSwitchA())
                        sw->mSwitch->onSwitchA();
                    if (sw->mSwitch->isValidSwitchB())
                        sw->mSwitch->offSwitchB();
                }
            }
        }
    }

    
}

void IceMan::exeDemoDown() {
    if (MR::isFirstStep(this)) {
        MR::tryStartDemoRegisteredMarioPuppetable(this, "Ž€–Sƒfƒ‚");
        MR::startAction(this, "DeathDemo");
    }

    if (mRotate && MR::isDemoCast(this, nullptr) && MR::isDemoActiveRegistered(this))
        mFrontVec.set(mFrontVecInit);

    if (MR::isActionEnd(this)) {
        for (s32 i = 0; i < mMeramera.size(); i++) {
            if (MR::isDead(mMeramera[i]))
                continue;
            mMeramera[i]->kill();
        }
        for (s32 i = 0; i < mIce.size(); i++) {
            if (MR::isDead(mIce[i]))
                continue;
            mIce[i]->kill();
        }
        for (s32 i = 0; i < mIceBox.size(); i++) {
            if (MR::isDead(mIceBox[i]))
                continue;
            mIceBox[i]->kill();
        }
        if (MR::isDemoActiveRegistered(this))
            MR::endDemo(this, nullptr);
        kill();
    }
}







namespace {
    static const char* hScaleJointName2[4] = { "WideInSide", "WideOutSide", "Hirgh1" };
}


IceManShockWave::IceManShockWave(const char* pName) : ModelObj("ÕŒ‚", pName, nullptr, MR::CategoryList_Auto, MR::CategoryList_Auto, MR::CategoryList_Auto, false) {
    initHitSensor(2);
    MR::addHitSensorEnemyAttack(this, "circle", 16, 15.0f, TVec3f(0.0f, -100.0f, 0.0f));
    MR::addHitSensorEnemyAttack(this, "circle_end", 16, 24.0f, TVec3f(0.0f, -100.0f, 0.0f));
}

void IceManShockWave::appear() {
    LiveActor::appear();
    MR::startAction(this, "Shock");
    HitSensor* sensor = getSensor("circle");
    sensor->mRadius = 0.0f;
}

void IceManShockWave::control() {
    TVec3f v7;
    MR::copyJointScale(this, hScaleJointName2[2], &v7);
    f32 v3 = 15.0f * v7.y;
    getSensor("circle")->mRadius = v3;
    MR::copyJointScale(this, hScaleJointName2[0], &v7);
    f32 v4 = 25.0f * v7.y;
    getSensor("circle_end")->mRadius = v4;


    if (MR::getBckFrame(this) == 55 && !mOwner->isNerve(&NrvIceMan::NrvDemoPowerUp::sInstance) && !mOwner->isNerve(&NrvIceMan::NrvDemoPowerUp2::sInstance)) {
        TVec3f position;
        getPosInRange(&position, 1599.0f, 1600.0f, MR::getRandomDegree());
        TVec3f scale(-mOwner->mGravity);
        scale.scale(75.0f);
        scale.add(mTranslation);
        scale.add(position);
        mOwner->trySummonIceBox(scale);
#if DEBUG
        OSReport("IceBox at %ff %ff %ff\n", scale.x, scale.y, scale.z);
#endif
    }

    if (MR::isActionEnd(this)) {
        kill();
    }
}

void IceManShockWave::attackSensor(HitSensor* pSender, HitSensor* pReceiver) {
    if (pSender != getSensor("circle_end") && MR::isSensorPlayer(pReceiver)) {
        HitSensor* sensor = getSensor("circle_end");
        TVec3f v17(sensor->mPosition);
        v17.sub(pReceiver->mPosition);
        f32 radius2 = pReceiver->mRadius;
        f32 radius1 = sensor->mRadius;

        if (PSVECMag(v17.toVecPtr()) < (radius1 + radius2)) {
            return;
        }

        TVec3f v15(pReceiver->mPosition);
        TVec3f v16;
        v15.sub(pSender->mPosition);
        MR::calcUpVec(&v16, this);

        if (__fabsf(v15.dot(v16)) < 200.0f) {
            MR::vecKillElement(v15, v16, &v15);
            MR::sendMsgEnemyAttackFlipMaximumToDir(pReceiver, pSender, v15);
        }
    }
}







#include "Game/Player/MarioHolder.h"

namespace MR {
    void initMarioResourceIce2(const JMapInfoIter& rIter) {
        const char* objName;
        MR::getObjectName(&objName, rIter);
        if (MR::isEqualString(objName, "IceMan"))
            MR::enablePlayerResourceFreezeIce();
    }
}