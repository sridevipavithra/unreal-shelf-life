#include "Coop/ShelfLifeCoopDirector.h"
#include "Modules/ModuleManager.h"
#include "ShelfLifeDemoAutopilotComponent.h"
#include "ShelfLifeSmokeTestComponent.h"
#include "ShelfLifeSplitTestComponent.h"

/** Attaches the automation component a run asked for (-ShelfLifeSmoke / -ShelfLifeDemo / -ShelfLifeSplitTest). */
class FShelfLifeDevModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		DirectorHandle = AShelfLifeCoopDirector::OnDirectorBeginPlay.AddStatic(&FShelfLifeDevModule::AttachAutomation);
	}

	virtual void ShutdownModule() override
	{
		AShelfLifeCoopDirector::OnDirectorBeginPlay.Remove(DirectorHandle);
	}

private:
	static void AttachAutomation(AShelfLifeCoopDirector* Director)
	{
		auto Attach = [Director](TSubclassOf<UActorComponent> Class)
		{
			UActorComponent* Component = NewObject<UActorComponent>(Director, Class);
			Director->AddInstanceComponent(Component);
			Component->RegisterComponent();
		};
		if (Director->IsSmokeTest())
		{
			Attach(UShelfLifeSmokeTestComponent::StaticClass());
		}
		if (Director->IsDemoRun())
		{
			Attach(UShelfLifeDemoAutopilotComponent::StaticClass());
		}
		if (Director->IsSplitTest())
		{
			Attach(UShelfLifeSplitTestComponent::StaticClass());
		}
	}

	FDelegateHandle DirectorHandle;
};

IMPLEMENT_MODULE(FShelfLifeDevModule, ShelfLifeDev);
