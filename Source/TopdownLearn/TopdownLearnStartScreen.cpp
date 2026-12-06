#include "TopdownLearnStartScreen.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "TopdownLearn.h"

#define LOCTEXT_NAMESPACE "TopdownLearnStartScreen"

void UTopdownLearnStartScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	SetVisibility(ESlateVisibility::Visible);

	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(FLinearColor(0.015f, 0.025f, 0.045f, 1.0f));
	Background->SetHorizontalAlignment(HAlign_Center);
	Background->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Background;

	UVerticalBox* Content = WidgetTree->ConstructWidget<UVerticalBox>();
	Background->SetContent(Content);

	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>();
	Title->SetText(LOCTEXT("Title", "TOPDOWN LEARN"));
	FSlateFontInfo TitleFont = Title->GetFont();
	TitleFont.Size = 48;
	Title->SetFont(TitleFont);
	Title->SetJustification(ETextJustify::Center);
	Content->AddChildToVerticalBox(Title)->SetHorizontalAlignment(HAlign_Center);

	UTextBlock* Prompt = WidgetTree->ConstructWidget<UTextBlock>();
	Prompt->SetText(LOCTEXT("Prompt", "Press any button to start"));
	FSlateFontInfo PromptFont = Prompt->GetFont();
	PromptFont.Size = 22;
	Prompt->SetFont(PromptFont);
	Prompt->SetJustification(ETextJustify::Center);
	UVerticalBoxSlot* PromptSlot = Content->AddChildToVerticalBox(Prompt);
	PromptSlot->SetHorizontalAlignment(HAlign_Center);
	PromptSlot->SetPadding(FMargin(0.0f, 24.0f, 0.0f, 0.0f));
}

void UTopdownLearnStartScreen::Show()
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (!PlayerController)
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Cannot show the start screen without an owning player."));
		return;
	}

	if (!PlayerController->IsPaused())
	{
		bPausedByStartScreen = PlayerController->SetPause(true);
		if (!bPausedByStartScreen)
		{
			UE_LOG(LogTopdownLearn, Warning, TEXT("Could not pause gameplay while the start screen is displayed."));
		}
	}

	AddToViewport(100);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(TakeWidget());
	PlayerController->SetInputMode(InputMode);
}

FReply UTopdownLearnStartScreen::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	return StartGame();
}

FReply UTopdownLearnStartScreen::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	return StartGame();
}

FReply UTopdownLearnStartScreen::NativeOnTouchStarted(const FGeometry& Geometry, const FPointerEvent& TouchEvent)
{
	return StartGame();
}

FReply UTopdownLearnStartScreen::StartGame()
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (!PlayerController)
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Cannot dismiss the start screen without an owning player."));
		return FReply::Handled();
	}

	if (bPausedByStartScreen && !PlayerController->SetPause(false))
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Could not resume gameplay from the start screen."));
		return FReply::Handled();
	}

	RemoveFromParent();
	FInputModeGameOnly InputMode;
	InputMode.SetConsumeCaptureMouseDown(false);
	PlayerController->SetInputMode(InputMode);
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
