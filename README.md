# SMG2 Ice Man

## Ice Man in SMG2

Ice Man is an unused object from Super Mario Galaxy that has some animations but lacks any code. Some filenames and labels hint at this being the early version of [Baron Brrr](https://github.com/SuperHackio/SMG2_IceMerameraKingReturns). Using Baron Brrr's code, Ice Man can finally be brought back to life, fully in SMG2!

Below is a list of everything that's included:
- The IceMan class for ProductMapObjDataTable.bcsv.
- The ObjectData files for IceMan.
- The JSON files for particle effects.

Below is a list of other things that you will need:
- A level editor.
- A particle editor with support for JSON files.
- The [SMG2_SpinningBox](https://github.com/SuperHackio/SMG2_SpinningBox) module.
- ActionSound entries with all sound labels for IceMan and IceManIce.
> *Note: If you have the Baron Brrr port in your mod, you can reuse those sounds by defining `IceMerameraKing` in IceMan's InitActor.bcsv. The trigger names are identical.*

## Credits
- [@Gabbo](https://github.com/Gabbo089) - Decompilation of IceMerameraKing.
- [@Super Hackio](https://github.com/SuperHackio) - Created IceMan code, partially based on IceMerameraKing, partially from scratch.

## Setup
It is adviced to reference the [template mod](https://youtu.be/PfwK-2djr4A) for this port. You can use the following parameters:

### IceMan
| Parameter | Description |
| --- | --- |
| Obj_arg0 | Power Star ID. Spawns the assigned Power Star when defeated. Optional. |
| Obj_arg7 | Rotate to player. True by default. |
| SW_DEAD | Gets activated when defeated. |
| SW_A | When activated, IceMan will attack Mario. It will stay idle when deactivated. |
| SW_B | IceMan can spawn Li'l Brr minions in the final phase. Once all minions are defeated, this switch will activate. |
> *Note: Custom particles and sounds can be defined via InitActor.bcsv.*

### IceManSwitch
| Parameter | Description |
| --- | --- |
| GeneratorID | Generator Object ID. Used to link instances of this object to IceMan. |
| Obj_arg0 | Health. The health left for IceMan at which SW_A activates. |
| Obj_arg1 | Deactivate after? If set, SW_A will be deactivated once IceMan doesn't have the specified health anymore. |
| SW_A | Gets activated once the specified health is reached. |

### SpinningBox
IceMan's shockwave attack spawns objects with the SpinningBox class. The total amount is defined by how many are placed down and linked to IceMan. The full list of Obj_args can be found on the [SMG2_SpinningBox](https://github.com/SuperHackio/SMG2_SpinningBox) page.
| Parameter | Description |
| --- | --- |
| GeneratorID | Generator Object ID. Used to link instances of this object to IceMan. |
> *Note: The respawn behaviour for SpinningBox is ignored when linked to IceMan.*

### IceMeramera
In the final phase, IceMan will spawn Li'l Brr minions. The amount is defined by how many are placed down and linked to IceMan. The full list of Obj_args can be found on the [Object Database](https://smgcommunity.github.io/galaxydatabase/config_Meramera.html) page.
| Parameter | Description |
| --- | --- |
| GeneratorID | Generator Object ID. Used to link instances of this object to IceMan. |
