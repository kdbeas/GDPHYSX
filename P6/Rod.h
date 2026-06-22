#pragma once
#include "particle.h"
#include "PhysicsWorld.h"
#include "ParticleLink.h"
#include "ParticleContact.h"

namespace P6 {
	class Rod : public P6::ParticleLink
	{
	public:
		float length = 1;
		float restitution = 0;
		ParticleContact* Getcontact() override;
	};
}