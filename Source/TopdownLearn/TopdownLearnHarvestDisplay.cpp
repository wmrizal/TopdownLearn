#include "TopdownLearnHarvestDisplay.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "TopdownLearnGameInstance.h"
#include "TopdownLearnInventory.h"
#include "TopdownLearnMushroomPatch.h"

#define LOCTEXT_NAMESPACE "TopdownLearnHarvestDisplay"

void UTopdownLearnHarvestDisplay::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Canvas;
	HarvestButton = WidgetTree->ConstructWidget<UButton>();
	HarvestButton->SetVisibility(ESlateVisibility::Hidden);
	HarvestButton->OnClicked.AddDynamic(this, &UTopdownLearnHarvestDisplay::Harvest);
	UCanvasPanelSlot* ButtonSlot = Canvas->AddChildToCanvas(HarvestButton);
	ButtonSlot->SetAnchors(FAnchors(0.5f, 1.0f));
	ButtonSlot->SetAlignment(FVector2D(0.5f, 1.0f));
	ButtonSlot->SetPosition(FVector2D(0.0f, -40.0f));
	ButtonSlot->SetAutoSize(true);
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
	Label->SetText(LOCTEXT("Harvest", "Harvest mushroom [E]"));
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = 20;
	Label->SetFont(Font);
	HarvestButton->AddChild(Label);

	Message = WidgetTree->ConstructWidget<UTextBlock>();
	Message->SetVisibility(ESlateVisibility::Hidden);
	Message->SetFont(Font);
	UCanvasPanelSlot* MessageSlot = Canvas->AddChildToCanvas(Message);
	MessageSlot->SetAnchors(FAnchors(0.5f, 1.0f));
	MessageSlot->SetAlignment(FVector2D(0.5f, 1.0f));
	MessageSlot->SetPosition(FVector2D(0.0f, -80.0f));
	MessageSlot->SetAutoSize(true);
}

void UTopdownLearnHarvestDisplay::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	Refresh();
}

void UTopdownLearnHarvestDisplay::Refresh()
{
	const APlayerController* Controller = GetOwningPlayer();
	const APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	bool bNearby = false;
	if (Pawn)
	{
		for (TActorIterator<ATopdownLearnMushroomPatch> It(GetWorld()); It; ++It)
		{
			if (It->HasNearbyMushroom(Pawn))
			{
				bNearby = true;
				break;
			}
		}
	}
	HarvestButton->SetVisibility(bNearby ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
}

void UTopdownLearnHarvestDisplay::Harvest()
{
	APlayerController* Controller = GetOwningPlayer();
	APawn* Pawn = Controller ? Controller->GetPawn() : nullptr;
	if (Pawn)
	{
		UTopdownLearnGameInstance* GameInstance = GetGameInstance<UTopdownLearnGameInstance>();
		UTopdownLearnInventory* Inventory = GameInstance ? GameInstance->GetInventory() : nullptr;
		for (TActorIterator<ATopdownLearnMushroomPatch> It(GetWorld()); It; ++It)
		{
			const EMushroomPickupResult Result = It->HarvestNearby(Pawn, Inventory);
			if (Result == EMushroomPickupResult::Collected)
			{
				ClearMessage();
				Refresh();
				return;
			}
			if (Result == EMushroomPickupResult::Full || Result == EMushroomPickupResult::SaveFailed)
			{
				Message->SetText(Result == EMushroomPickupResult::Full
					? LOCTEXT("InventoryFull", "Inventory full: weight or space limit reached.")
					: LOCTEXT("InventorySaveFailed", "Could not save inventory. Mushroom not collected."));
				Message->SetVisibility(ESlateVisibility::HitTestInvisible);
				GetWorld()->GetTimerManager().SetTimer(MessageTimer, this, &UTopdownLearnHarvestDisplay::ClearMessage, 3.0f, false);
				return;
			}
		}
	}
}

void UTopdownLearnHarvestDisplay::ClearMessage()
{
	GetWorld()->GetTimerManager().ClearTimer(MessageTimer);
	Message->SetVisibility(ESlateVisibility::Hidden);
}

#undef LOCTEXT_NAMESPACE
