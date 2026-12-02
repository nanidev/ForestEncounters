modded class MissionServer
{
    override void OnInit()
    {
        super.OnInit();
        
        FEConfig.Load();
        
        float intervalMs = FEConfig.Get().ScanIntervalSeconds * 1000.0;
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.FE_ScanTick, intervalMs, true);

        // Gunfights run on their own faster tick so gaps between their flocks aren't rounded to the scan interval
        GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(this.FE_GunfightTick, FEConfig.Get().GunfightTickMs, true);

        Print("[ForestEncounters] Initialized server scanner.");
    }

    void FE_ScanTick()
    {
        FEManager.Get().OnServerTick();
    }

    void FE_GunfightTick()
    {
        FEManager.Get().OnGunfightTick();
    }
}
