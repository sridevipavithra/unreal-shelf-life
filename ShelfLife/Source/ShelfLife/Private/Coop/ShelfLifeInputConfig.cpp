#include "Coop/ShelfLifeInputConfig.h"

#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"

namespace ShelfLife::Input::Private
{
	UInputAction* MakeAction(UObject* Outer, const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(Outer, Name);
		Action->ValueType = Type;
		return Action;
	}

	/** WASD-style 2D axis: Up/Down feed Y (swizzled), Left is negated X. */
	void MapAxisKeys(UInputMappingContext* Context, UInputAction* Action, const FKey& Up, const FKey& Down, const FKey& Left, const FKey& Right)
	{
		Context->MapKey(Action, Up).Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));
		FEnhancedActionKeyMapping& DownMapping = Context->MapKey(Action, Down);
		DownMapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));
		DownMapping.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
		Context->MapKey(Action, Left).Modifiers.Add(NewObject<UInputModifierNegate>(Context));
		Context->MapKey(Action, Right);
	}
}

void UShelfLifeInputConfig::Build()
{
	using namespace ShelfLife::Input::Private;
	SharedContext = NewObject<UInputMappingContext>(this, TEXT("IMC_ShelfLife_Shared"));
	TockContext = NewObject<UInputMappingContext>(this, TEXT("IMC_ShelfLife_Tock"));

	struct FBinding
	{
		EShelfLifeAction Action;
		const TCHAR* Name;
		FKey Key;
		FKey Pad;
	};
	// One job per button: E uses devices (solo: also picks Tock up), right mouse / RT throws Tock's chain.
	const FBinding Bindings[] = {
		{ EShelfLifeAction::Interact, TEXT("IA_SL_Interact"), EKeys::E, EKeys::Gamepad_FaceButton_Left },              // X: use / hop onto Pip
		{ EShelfLifeAction::TimeLock, TEXT("IA_SL_TimeLock"), EKeys::Q, EKeys::Gamepad_FaceButton_Top },               // Y
		{ EShelfLifeAction::Ability, TEXT("IA_SL_Ability"), EKeys::X, EKeys::Gamepad_DPad_Left },
		{ EShelfLifeAction::Dodge, TEXT("IA_SL_Dodge"), EKeys::V, EKeys::Gamepad_DPad_Right },                         // B is sneak
		{ EShelfLifeAction::Swap, TEXT("IA_SL_Swap"), EKeys::Tab, EKeys::Gamepad_Special_Left },
		{ EShelfLifeAction::Join, TEXT("IA_SL_Join"), EKeys::P, EKeys::Gamepad_Special_Right },
		{ EShelfLifeAction::Help, TEXT("IA_SL_Help"), EKeys::H, EKeys::Gamepad_DPad_Down },
		{ EShelfLifeAction::Chain, TEXT("IA_SL_Chain"), EKeys::RightMouseButton, EKeys::Gamepad_RightTrigger },       // RT: chain
		{ EShelfLifeAction::Release, TEXT("IA_SL_Release"), EKeys::R, EKeys::Gamepad_LeftTrigger },                    // LT / R: let go
		{ EShelfLifeAction::Jump, TEXT("IA_SL_Jump"), EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom },             // A / Space: jump (Tock)
	};
	for (const FBinding& Binding : Bindings)
	{
		UInputAction* Action = MakeAction(this, Binding.Name, EInputActionValueType::Boolean);
		Actions.Add(Binding.Action, Action);
		SharedContext->MapKey(Action, Binding.Key);
		SharedContext->MapKey(Action, Binding.Pad);
	}

	TockMove = MakeAction(this, TEXT("IA_SL_TockMove"), EInputActionValueType::Axis2D);
	TockLookMouse = MakeAction(this, TEXT("IA_SL_TockLookMouse"), EInputActionValueType::Axis2D);
	TockLookStick = MakeAction(this, TEXT("IA_SL_TockLookStick"), EInputActionValueType::Axis2D);
	MapAxisKeys(TockContext, TockMove, EKeys::W, EKeys::S, EKeys::A, EKeys::D);
	TockContext->MapKey(TockMove, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(TockContext));
	TockContext->MapKey(TockLookMouse, EKeys::Mouse2D);
	TockContext->MapKey(TockLookStick, EKeys::Gamepad_Right2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(TockContext));

	// Player 2 on the same keyboard (added once split screen is on): IJKL move, arrows look, U use, O brace, Y lock, N rewind.
	SharedKeyboardP2 = NewObject<UInputMappingContext>(this, TEXT("IMC_ShelfLife_P2Keyboard"));
	P2Move = MakeAction(this, TEXT("IA_SL_P2Move"), EInputActionValueType::Axis2D);
	P2Look = MakeAction(this, TEXT("IA_SL_P2Look"), EInputActionValueType::Axis2D);
	MapAxisKeys(SharedKeyboardP2, P2Move, EKeys::I, EKeys::K, EKeys::J, EKeys::L);
	MapAxisKeys(SharedKeyboardP2, P2Look, EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right);
	const TPair<EShelfLifeAction, FKey> P2Keys[] = {
		{ EShelfLifeAction::P2Interact, EKeys::U }, { EShelfLifeAction::P2Brace, EKeys::O },
		{ EShelfLifeAction::P2Lock, EKeys::Y }, { EShelfLifeAction::P2Rewind, EKeys::N } };
	for (const TPair<EShelfLifeAction, FKey>& P2Key : P2Keys)
	{
		UInputAction* Action = MakeAction(this, *FString::Printf(TEXT("IA_SL_P2_%d"), static_cast<int32>(P2Key.Key)), EInputActionValueType::Boolean);
		Actions.Add(P2Key.Key, Action);
		SharedKeyboardP2->MapKey(Action, P2Key.Value);
	}
}
