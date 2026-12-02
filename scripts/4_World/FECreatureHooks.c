// Scavenger hook: the server calls EEKilled when a zombie or animal dies
modded class ZombieBase
{
	override void EEKilled(Object killer)
	{
		super.EEKilled(killer);
		if (GetGame().IsServer()) FEWildlife.Get().OnCreatureKilled(GetPosition(), killer);
	}
}

modded class AnimalBase
{
	override void EEKilled(Object killer)
	{
		super.EEKilled(killer);
		if (GetGame().IsServer()) FEWildlife.Get().OnCreatureKilled(GetPosition(), killer);
	}
}

modded class PlayerBase
{
	override void EEKilled(Object killer)
	{
		super.EEKilled(killer);
		if (GetGame().IsServer()) FEWildlife.Get().OnCreatureKilled(GetPosition(), killer);
	}
}
