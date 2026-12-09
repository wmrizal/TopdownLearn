#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TopdownLearnStartScreen.generated.h"

UCLASS()
class UTopdownLearnStartScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	void Show();
	void ShowGameComplete();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
	virtual FReply NativeOnTouchStarted(const FGeometry& Geometry, const FPointerEvent& TouchEvent) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;

private:
	FReply StartGame();
	bool bPausedByStartScreen = false;
	bool bGameComplete = false;
	bool bQuitPromptShown = false;
	double CompletionScreenShownAt = 0.0;
};
