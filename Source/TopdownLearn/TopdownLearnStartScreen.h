#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TopdownLearnStartScreen.generated.h"

class USoundBase;

UCLASS()
class UTopdownLearnStartScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	void Show();
	void ShowGameComplete();

	/** Sound played when the start screen is dismissed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Start Screen|Audio")
	TObjectPtr<USoundBase> ExitSound;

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
