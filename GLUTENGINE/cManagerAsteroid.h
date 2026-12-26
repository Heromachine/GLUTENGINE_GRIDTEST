#ifndef MANAGE_ASTEROID_H
#define MANAGE_ASTEROID_H
#include <ctime>
#include <random>
#include "cBaseNode.h"
#include "cGrid.h"
#include "cAsteroid.h"
#include "cUpgrades.h"


class ManagerAsteroid : public BaseNode
{
private:
	int maxCuster = 1000;


	int tilesFound = 0;
	int currentTile;
	float highestX;
	float lowestX;
	float lowestY;
	float highestY;
	float asteroidSpeed = 0.05;
	vector <Asteroid> cluster;

	// The next wave is chosen early, so the player can be shown where it will be.
	struct NextRock { float x; AsteroidKind kind; };
	vector<NextRock> next;
	int ticksWaited = 0;
	int stage = 0;
	unsigned int lastID = 0;
	void chooseNext()
	{
		next.clear();
		ticksWaited = 0;
		for (int i = 0; i < waveSize(stage); i++)
		{
			// Keep rocks of one wave apart: use the best of a few random spots.
			NextRock best = { 0, randKind() };
			float bestGap = -1;
			for (int tries = 0; tries < 8; tries++)
			{
				float x = randXPos(), gap = 1000;
				for (size_t k = 0; k < next.size(); k++)
					gap = min(gap, fabs(x - next[k].x));
				if (gap > bestGap) { bestGap = gap; best.x = x; }
				if (bestGap > 16) break;
			}
			next.push_back(best);
		}
	}

public:
	
	ManagerAsteroid()
	{
	
	
	}
	ManagerAsteroid(Grid &grid)
	{
		init(grid);
	}
	void init(Grid &grid)
	{
		srand(time(0));
		setBorders
		(
			/*left*/grid.getTilePosX(0),
			/*right*/grid.getTilePosX(grid.getCol() - 1),// - 1) + grid.getTileWidth(0) + (grid.getTileGap() * grid.getCol()),
			/*top*/grid.getTilePosY(0),
			/*bottom*/grid.getTilePosY(grid.getRow() * grid.getCol() - 1)

		);

		this->setPosX(lowestX);
		this->setPosY(highestY);
		this->setPosZ(0.0f);	
		chooseNext();
	}
	vector<Asteroid> &getAsteroids()
	{
		return cluster; 
	}
	Asteroid &GetAsteroid(int i)
	{
		return cluster.at(i);
	}
	void resetAstroids()
	{
		this->asteroidSpeed = 0.05;
		this->stage = 0;
		this->maxCuster = 1000;
		chooseNext();
	
	
	
	}
	void clearCluster()
	{
	
		this->cluster.clear();
	
	}
	void setMaxCluster(int i)
	{
		this->maxCuster = i;
	
	}
	void printMaxAstroids()
	{
		cout << this->maxCuster;
	
	}
	void deactivateAsteroid(int i)
	{
		cluster.at(i).setActive(false);
	}
	void deleteAteroid(int i)
	{
		cluster.erase(cluster.begin() + i);
	}	

	void hitAsteroid(int i, float damage = 50)
	{
		cluster.at(i).takeHit(damage);
	}
	void updateHits()
	{
		for (int i = getClusterSize() - 1; i >= 0; i--)
		{
			cluster.at(i).fadeFlash();
			if (cluster.at(i).isFinished())
				eraseAsteroid(i);
		}
	}

	float getAsteroidCenterX(int i)
	{
		return cluster.at(i).getCenterX();
	
	}
	float getAsteroidCenterY(int i)
	{
		return cluster.at(i).getCenterY();
	}
	float getAsteroidPosX(int i)
	{
		return cluster.at(i).getPosX();
	}
	float getAsteroidPosY(int i)
	{
		return cluster.at(i).getPosY();
	}
	float getAsteroidPosZ(int i)
	{
		return cluster.at(i).getPosZ();
	}
	AsteroidKind randKind()
	{
		int roll = rand() % 100;
		if (roll < cometChance(stage)) return COMET;
		if (roll < cometChance(stage) + splitterChance(stage)) return SPLITTER;
		roll = rand() % 100;
		return roll < 40 ? SMALL_ROCK : roll < 78 ? MEDIUM_ROCK : LARGE_ROCK;
	}
	// How far a rock falls each tick.
	float getFallSpeed(int i)
	{
		return asteroidSpeed * cluster.at(i).getSpeed();
	}
	int randXPos()
	{		
		 float randPos = lowestX + static_cast <float> (rand()) / (static_cast <float> (RAND_MAX / (highestX - lowestX)));
		 return randPos;	
	}
	int getClusterSize()
	{
		return this->cluster.size();
	}
	int getCurrentTileID()
	{
		return currentTile;
	}
	void eraseAsteroid(int i)
	{
		cluster.erase(cluster.begin() + i);	
	}
	void setCurrentTileID(int id)
	{
		currentTile = id;
	}

	void setBorders(float left, float right, float top, float bottom)
	{
		lowestX = left;
		highestX = right;
		highestY = bottom;
		lowestY = top;

	}
	void damageEarth(int &health)
	{
		if (health > 0)
		health -= 5;

		if (health < 0)
			health = 0;
	
	}
	void addAsteroid(float x, float y, float z, float h, AsteroidKind kind = MEDIUM_ROCK)
	{
		Asteroid Ast(kind);
		Ast.setPosX(x);
		Ast.setPosY(y);
		Ast.setPosZ(z);
		Ast.setHeath(h);
		Ast.setActive(true);
		Ast.setID(++lastID);
		cluster.push_back(Ast);
	
	}
	bool hasNext() { return maxCuster > 0; }
	float getNextX(int i = 0) { return next.at(i).x; }
	float getNextY() { return this->getPosY(); }
	AsteroidKind getNextKind(int i = 0) { return next.at(i).kind; }
	int getNextCount() { return next.size(); }
	// 0 just after a wave, 1 when the next is about to appear.
	float getNextNearness()
	{
		return min(1.0f, ticksWaited / (float)waveTicks(stage));
	}
	void setStage(int s)
	{
		stage = s;
		asteroidSpeed = rockSpeed(s);
	}
	void setSides(float left, float right)
	{
		lowestX = left;
		highestX = right;
	}
	void releaseAstroid()
	{
		if (!hasNext() || ++ticksWaited < waveTicks(stage))
			return;
		for (size_t i = 0; i < next.size(); i++) // rocks never run out
			addAsteroid(next[i].x, this->getPosY(), this->getPosZ(), rockStats(next[i].kind).health * rockToughness(stage), next[i].kind);
		chooseNext();
	}
	void projectAsteroid(int &health)
	{
		
		if (cluster.size() > 0)
			for (int i = 0; i < cluster.size(); i++)
			{
			
				float newpos = cluster.at(i).getPosY() - getFallSpeed(i);
				cluster.at(i).setPosY(newpos);
				if (cluster.at(i).getSideSpeed() != 0)
				{
					float x = cluster.at(i).getPosX() + cluster.at(i).getSideSpeed();
					if (x < lowestX || x > highestX) // bounce off the walls
					{
						x = max(lowestX, min(highestX, x));
						cluster.at(i).setSideSpeed(-cluster.at(i).getSideSpeed());
					}
					cluster.at(i).setPosX(x);
				}

				if (cluster.at(i).getPosY() < lowestY )
				{
					bool alive = cluster.at(i).isActive(); // already shot ones do no harm
					cluster.erase(cluster.begin() + i);
					--i; // the next one just moved into this place
					if (alive)
						damageEarth(health);
				}
			}
	}





};


#endif // !SPACE_SHIP_H


