 #ifndef PhysicsList_h
 #define PhysicsList_h 1

#include "globals.hh"
#include "G4VModularPhysicsList.hh"

 
 class PhysicsList : public G4VModularPhysicsList
 {
	   public:
     //explicit
     PhysicsList(G4int ver = 1);


	     virtual ~PhysicsList()=default;
    PhysicsList(const PhysicsList &)=delete;
    PhysicsList & operator=(const PhysicsList &)=delete;

  // SetCuts()
	  void SetCuts();
 //	virtual void ConstructParticle();
 	// void ConstructProcess();


	 };
 
 #endif


