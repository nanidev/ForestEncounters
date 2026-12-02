modded class Weapon_Base
{
    override void EEFired(int muzzleType, int mode, string ammoType)
    {
        super.EEFired(muzzleType, mode, ammoType);
        
        if (GetGame().IsServer())
        {
            bool silenced = GetAttachedSuppressor() != null;
            // Identify the shooter so the per-player gunfight lock can apply
            int shooterId = -1;
            PlayerBase shooter = PlayerBase.Cast(GetHierarchyRootPlayer());
            if (shooter && shooter.GetIdentity()) shooterId = shooter.GetIdentity().GetPlayerId();
            FEManager.Get().OnGunshotFired(GetPosition(), silenced, shooterId);
        }
    }
}
