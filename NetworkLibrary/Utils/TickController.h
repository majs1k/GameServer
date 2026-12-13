// -------------------------------------------------------------------
// 
// 틱 컨트롤러
//
// ms 단위 계산
// 완벽한 고정프레임 불가 -> delteTime 변수 필요 (로직에서 활용)
// 프레임 밀리면 다음 구간에서 보정
// 
// cf. 패킷(메시지) TPS와 DB TPS 별개
//
// -------------------------------------------------------------------
#pragma once


class TickController
{
public:

	TickController(int targetFps);

	int DeltaTimeMS() const;
	int Fps() const;
	void Update();

private:

	int targetFps_;

	unsigned long frameStartTime_;
	unsigned long curTime_;
	unsigned long fpsStartTime_;
	int deltaTime_;

	int curFps_;
	int frameCount_;
};
