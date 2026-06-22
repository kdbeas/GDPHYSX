#pragma once

#include "particle.h"

namespace P6
{
	class ParticleContact
	{
	public:
		Particle* particles[2];
		float restitution;
		float depth;
		glm::vec3 contactNormal;

		void Resolve(float deltaTime);

	protected:
		float GetSeparatingSpeed();
		void ResolveVelocity(float time);
	};
}
