#pragma once

#include "particle.h"

// forward declarations to avoid circular includes
namespace P6 { class ParticleContact; }

namespace P6
{
	

	class ParticleLink
	{
	public:
		Particle* particles[2];
		virtual ParticleContact* Getcontact() {
			return nullptr;
		}
	protected:
		float CurrentLength();
	};
}
