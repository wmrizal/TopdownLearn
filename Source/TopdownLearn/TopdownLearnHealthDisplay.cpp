#include "TopdownLearnHealthDisplay.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "TopdownLearnCharacter.h"

#define LOCTEXT_NAMESPACE "TopdownLearnHealthDisplay"

void UTopdownLearnHealthDisplay::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::HitTestInvisible);

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	HealthPanel = WidgetTree->ConstructWidget<UBorder>();
	HealthPanel->SetBrushColor(FLinearColor(0.015f, 0.025f, 0.045f, 0.85f));
	HealthPanel->SetPadding(FMargin(16.0f, 10.0f));
	HealthPanel->SetVisibility(ESlateVisibility::Hidden);
	UCanvasPanelSlot* HealthSlot = Canvas->AddChildToCanvas(HealthPanel);
	HealthSlot->SetAnchors(FAnchors(1.0f, 0.0f));
	HealthSlot->SetAlignment(FVector2D(1.0f, 0.0f));
	HealthSlot->SetPosition(FVector2D(-24.0f, 24.0f));
	HealthSlot->SetAutoSize(true);

	HealthText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HealthText"));
	FSlateFontInfo Font = HealthText->GetFont();
	Font.Size = 24;
	HealthText->SetFont(Font);
	HealthPanel->SetContent(HealthText);
}

void UTopdownLearnHealthDisplay::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	RefreshHealth();
}

void UTopdownLearnHealthDisplay::RefreshHealth()
{
	const APlayerController* PlayerController = GetOwningPlayer();
	ATopdownLearnCharacter* Character = PlayerController
		? Cast<ATopdownLearnCharacter>(PlayerController->GetPawn()) : nullptr;
	if (!Character)
	{
		HealthPanel->SetVisibility(ESlateVisibility::Hidden);
		DisplayedCharacter.Reset();
		return;
	}

	HealthPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (DisplayedCharacter.Get() != Character || DisplayedHealth != Character->GetHealth()
		|| DisplayedMaxHealth != Character->GetMaxHealth())
	{
		DisplayedCharacter = Character;
		DisplayedHealth = Character->GetHealth();
		DisplayedMaxHealth = Character->GetMaxHealth();
		HealthText->SetText(FText::Format(LOCTEXT("HealthFormat", "Health: {0} / {1}"),
			FText::AsNumber(DisplayedHealth), FText::AsNumber(DisplayedMaxHealth)));
	}
}

#undef LOCTEXT_NAMESPACE
