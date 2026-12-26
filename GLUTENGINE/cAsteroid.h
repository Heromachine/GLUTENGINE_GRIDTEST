#ifndef CLASS_ASTEROID_H
#define CLASS_ASTEROID_H
#include"cBaseNode.h"


// Saved games store these numbers, so add new kinds at the end.
enum AsteroidKind { SMALL_ROCK, MEDIUM_ROCK, LARGE_ROCK, COMET, SPLITTER, SHARD, KIND_COUNT };

// The kinds. Change the numbers here to rebalance the game.
struct RockStats
{
	float size;   // compared with the original rock
	float speed;  // compared with the original rock
	float health; // a bullet takes 50
	int width;    // the ship is hurt more by wider rocks
};
inline const RockStats &rockStats(AsteroidKind kind)
{
	static const RockStats stats[] =
	{
		{ 0.5f,  1.8f,  50, 2 }, // small: 1 hit
		{ 1.0f,  1.0f, 100, 4 }, // medium: 2 hits
		{ 1.5f, 0.55f, 250, 6 }, // large: 5 hits
		{ 0.6f,  4.5f,  50, 3 }, // comet: 1 hit, but very fast
		{ 1.3f,  0.8f, 150, 5 }, // splitter: 3 hits, then breaks into shards
		{ 0.45f, 2.2f,  50, 2 }, // shard: 1 hit, flies sideways and bounces
	};
	return stats[kind];
}

class Asteroid : public BaseNode
{
private:

	int iWidth;
	int iHeight;

	float health;
	bool bActive = true;

	float CenterX;
	float CenterY;

	float radius;

	AsteroidKind kind = MEDIUM_ROCK;
	bool damaged = false;
	float sideSpeed = 0; // sideways movement per tick
	int flash = 0; // ticks left of bright red after a hit



public:
	//CONSTRUCTORS
	Asteroid() {}

	Asteroid(int w, int h)
	{
		health = 100;
		iWidth = w;
		iHeight = h;
		radius = w/2; 
		CalCenter();
	}
	Asteroid(AsteroidKind k) : Asteroid(rockStats(k).width, rockStats(k).width)
	{
		kind = k;
		health = rockStats(k).health;
	}
	Asteroid(int size)
	{
		iWidth = size;
		iHeight = size;
	}


	void CalCenter()
	{
		CenterX = iWidth / 2;
		CenterY = iHeight / 2; 	
	}
	int getCenterX()
	{
		return CenterX;
	}
	int getCenterY()
	{
		return CenterY; 
	}
	int getWidth()
	{
		return iWidth;
	}
	int getHeight()
	{
		return iHeight;
	}
	float getRadius()
	{
		return radius; 
	}
	float getHealth()
	{
		return this->health;
	}
	float reduceHealth(float r)
	{
		
		health -= r;
		return this->health;
		
	}



	// A shot landed: flash red. At zero health it stops being solid and is
	// removed when the flash ends.
	void takeHit(float damage)
	{
		health -= damage;
		damaged = true;
		flash = 10;
		if (health <= 0)
		{
			bActive = false;
			flash = 4; // the burst takes over
		}
	}
	void fadeFlash()
	{
		if (flash > 0) --flash;
	}
	AsteroidKind getKind() { return kind; }
	float getSideSpeed() { return sideSpeed; }
	void setSideSpeed(float s) { sideSpeed = s; }
	float getSize() { return rockStats(kind).size; }
	float getSpeed() { return rockStats(kind).speed; }
	bool isFlashing() { return flash > 0; }
	// Later rocks start above their usual health, so remember being hit too.
	bool isDamaged() { return damaged || health < rockStats(kind).health; }
	bool isFinished() { return !bActive && flash == 0; }

	bool isActive()
	{
		return bActive;
	}
	//VOID FUNCTIONS
	void setWidth(int           w)
	{
		iWidth = w;
	}
	void setHeight(int           h)
	{
		iHeight = h;
	}

	void setActive(bool          b)
	{
		this->bActive = b;
	}
	void setHeath(float h)
	{
		this->health = h; 
	}

};
#endif // !CLASS_Asteroid_H


