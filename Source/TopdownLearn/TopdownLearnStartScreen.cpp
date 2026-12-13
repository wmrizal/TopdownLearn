#include "TopdownLearnStartScreen.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Sound/SoundBase.h"
#include "TopdownLearn.h"

#define LOCTEXT_NAMESPACE "TopdownLearnStartScreen"

namespace
{
	constexpr double CompletionQuitDelaySeconds = 5.0;
}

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

	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Title"));
	Title->SetText(LOCTEXT("Title", "TOPDOWN LEARN"));
	FSlateFontInfo TitleFont = Title->GetFont();
	TitleFont.Size = 48;
	Title->SetFont(TitleFont);
	Title->SetJustification(ETextJustify::Center);
	Content->AddChildToVerticalBox(Title)->SetHorizontalAlignment(HAlign_Center);

	UTextBlock* Prompt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Prompt"));
	Prompt->SetText(LOCTEXT("Prompt", "Press any button to start\nClick or tap the green goal to finish"));
	FSlateFontInfo PromptFont = Prompt->GetFont();
	PromptFont.Size = 22;
	Prompt->SetFont(PromptFont);
	Prompt->SetJustification(ETextJustify::Center);
	UVerticalBoxSlot* PromptSlot = Content->AddChildToVerticalBox(Prompt);
	PromptSlot->SetHorizontalAlignment(HAlign_Center);
	PromptSlot->SetPadding(FMargin(0.0f, 24.0f, 0.0f, 0.0f));
}

void UTopdownLearnStartScreen::ShowGameComplete()
{
	UTextBlock* Title = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("Title")));
	UTextBlock* Prompt = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("Prompt")));
	if (!Title || !Prompt)
	{
		UE_LOG(LogTopdownLearn, Error, TEXT("Cannot show the game complete screen: widgets are missing."));
		return;
	}

	bGameComplete = true;
	Title->SetText(LOCTEXT("CompleteTitle", "GAME COMPLETE"));
	Prompt->SetText(LOCTEXT("CompleteMessage", "You reached the goal!"));
	Show();
	CompletionScreenShownAt = FPlatformTime::Seconds();
}

void UTopdownLearnStartScreen::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);

	if (bGameComplete && !bQuitPromptShown && FPlatformTime::Seconds() - CompletionScreenShownAt >= CompletionQuitDelaySeconds)
	{
		bQuitPromptShown = true;
		if (UTextBlock* Prompt = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("Prompt"))))
		{
			Prompt->SetText(LOCTEXT("CompletePrompt", "You reached the goal!\nPress any button to quit"));
		}
		else
		{
			UE_LOG(LogTopdownLearn, Error, TEXT("Cannot show the quit prompt: prompt widget is missing."));
		}
	}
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
	if (bGameComplete && KeyEvent.IsRepeat())
	{
		return FReply::Handled();
	}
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

FReply UTopdownLearnStartScreen::NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	return bGameComplete ? StartGame() : Super::NativeOnMouseWheel(Geometry, MouseEvent);
}

FReply UTopdownLearnStartScreen::StartGame()
{
	if (bGameComplete)
	{
		if (FPlatformTime::Seconds() - CompletionScreenShownAt >= CompletionQuitDelaySeconds)
		{
			APlayerController* PlayerController = GetOwningPlayer();
			if (PlayerController)
			{
				UKismetSystemLibrary::QuitGame(this, PlayerController, EQuitPreference::Quit, false);
			}
			else
			{
				UE_LOG(LogTopdownLearn, Error, TEXT("Cannot quit from the game complete screen without an owning player."));
			}
		}
		return FReply::Handled();
	}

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

	if (ExitSound)
	{
		UGameplayStatics::PlaySound2D(this, ExitSound);
	}

	RemoveFromParent();
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	PlayerController->SetInputMode(InputMode);
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
