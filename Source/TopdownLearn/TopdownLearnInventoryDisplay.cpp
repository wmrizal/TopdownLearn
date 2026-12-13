#include "TopdownLearnInventoryDisplay.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "TopdownLearnGameInstance.h"
#include "TopdownLearnInventory.h"

#define LOCTEXT_NAMESPACE "TopdownLearnInventoryDisplay"

void UTopdownLearnInventoryDisplay::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::Hidden);

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	WidgetTree->RootWidget = Canvas;

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(FLinearColor(0.015f, 0.025f, 0.045f, 0.95f));
	Panel->SetPadding(FMargin(24.0f));
	UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(Panel);
	PanelSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	PanelSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	PanelSlot->SetAutoSize(true);

	InventoryText = WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo Font = InventoryText->GetFont();
	Font.Size = 24;
	InventoryText->SetFont(Font);
	Panel->SetContent(InventoryText);
}

void UTopdownLearnInventoryDisplay::Toggle()
{
	if (GetVisibility() == ESlateVisibility::Visible)
	{
		SetVisibility(ESlateVisibility::Hidden);
		return;
	}

	const UTopdownLearnGameInstance* GameInstance = GetGameInstance<UTopdownLearnGameInstance>();
	const UTopdownLearnInventory* Inventory = GameInstance ? GameInstance->GetInventory() : nullptr;
	if (Inventory)
	{
		InventoryText->SetText(FText::Format(
			LOCTEXT("Inventory", "Inventory [I to close]\n\nMushrooms: {0}\nWeight: {1} / 20 kg\nSpace: {2} / 1000 L"),
			FText::AsNumber(Inventory->GetMushroomCount()),
			FText::AsNumber(Inventory->GetWeightGrams() / 1000.0),
			FText::AsNumber(Inventory->GetVolumeMilliliters() / 1000.0)));
	}
	else
	{
		InventoryText->SetText(LOCTEXT("InventoryUnavailable", "Inventory unavailable. Check the game log.\n[I to close]"));
	}
	SetVisibility(ESlateVisibility::Visible);
}

#undef LOCTEXT_NAMESPACE
