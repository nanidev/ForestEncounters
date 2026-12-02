class CfgPatches
{
    class ForestEncounters
    {
        units[] = {};
        weapons[] = {};
        requiredVersion = 0.1;
        requiredAddons[] =
        {
            "DZ_Data",
            "DZ_Scripts",
            "DZ_Sounds_Effects"
        };
    };
};

class CfgMods
{
    class ForestEncounters
    {
        dir = "ForestEncounters";
        picture = "";
        action = "";
        hideName = 1;
        hidePicture = 1;
        name = "Forest Encounters";
        credits = "nanidev";
        author = "nanidev";
        version = "0.1.0";
        extra = 0;
        type = "mod";
        dependencies[] = { "Game", "World", "Mission" };

        class defs
        {
            class gameScriptModule
            {
                value = "";
                files[] = { "ForestEncounters/scripts/3_Game" };
            };
            class worldScriptModule
            {
                value = "";
                files[] = { "ForestEncounters/scripts/4_World" };
            };
            class missionScriptModule
            {
                value = "";
                files[] = { "ForestEncounters/scripts/5_Mission" };
            };
        };
    };
};

// Samples reference vanilla DayZ crow recordings (DZ\sounds\ai\animals\crows).
// They are loaded from the base game, so no audio files are shipped with the mod.
class CfgSoundShaders
{
    class FE_Crow_SoundShader
    {
        samples[] =
        {
            {"DZ\sounds\ai\animals\crows\Crow1_0", 1},
            {"DZ\sounds\ai\animals\crows\Crow1_1", 1},
            {"DZ\sounds\ai\animals\crows\Crow1_2", 1},
            {"DZ\sounds\ai\animals\crows\Crow1_3", 1},
            {"DZ\sounds\ai\animals\crows\Crow2_0", 1},
            {"DZ\sounds\ai\animals\crows\Crow2_1", 1},
            {"DZ\sounds\ai\animals\crows\Crow2_2", 1},
            {"DZ\sounds\ai\animals\crows\Crow2_3", 1},
            {"DZ\sounds\ai\animals\crows\Crow2_4", 1},
            {"DZ\sounds\ai\animals\crows\Crow2_5", 1},
            {"DZ\sounds\ai\animals\crows\Crow3_0", 1},
            {"DZ\sounds\ai\animals\crows\Crow3_1", 1},
            {"DZ\sounds\ai\animals\crows\Crow3_2", 1},
            {"DZ\sounds\ai\animals\crows\Crow3_3", 1}
        };
        volume = 1.0;
        range = 800;
        rangeCurve[] = {{0, 1.0}, {300, 0.8}, {600, 0.5}, {800, 0.0}};
    };

    // Vanilla bush-run rustles from DZ\sounds\Characters\movement\vegetation, played as the flock bursts out of cover
    class FE_Bush_SoundShader
    {
        samples[] =
        {
            {"DZ\sounds\Characters\movement\vegetation\bush_run_1", 1},
            {"DZ\sounds\Characters\movement\vegetation\bush_run_2", 1},
            {"DZ\sounds\Characters\movement\vegetation\bush_run_3", 1},
            {"DZ\sounds\Characters\movement\vegetation\bush_run_4", 1},
            {"DZ\sounds\Characters\movement\vegetation\bush_run_5", 1},
            {"DZ\sounds\Characters\movement\vegetation\bush_run_6", 1},
            {"DZ\sounds\Characters\movement\vegetation\bush_run_7", 1},
            {"DZ\sounds\Characters\movement\vegetation\bush_run_8", 1}
        };
        volume = 0.8;
        range = 800;
        rangeCurve[] = {{0, 1.0}, {300, 0.7}, {600, 0.4}, {800, 0.0}};
    };

    // Vanilla branch footstep snaps from DZ\sounds\Characters\movement\footstep\additional\branches. These are the twig snaps the game plays when walking through brush
    class FE_StickSnap_SoundShader
    {
        samples[] =
        {
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_1", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_2", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_3", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_4", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_5", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_6", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_7", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_8", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_9", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_10", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_11", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_12", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_13", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_14", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_15", 1},
            {"DZ\sounds\Characters\movement\footstep\additional\branches\add_16", 1}
        };
        volume = 1.0;
        range = 120;
        rangeCurve[] = {{0, 1.0}, {40, 0.8}, {80, 0.5}, {120, 0.0}};
    };

    // Vanilla bird recordings from DZ\sounds\environment (Sakhal forest crows, ravens)
    class FE_ForestCrow_SoundShader
    {
        samples[] =
        {
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_01", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_02", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_03", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_04", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_05", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_06", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_07", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_08", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_09", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_10", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_11", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_12", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_13", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_14", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_15", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_16", 1},
            {"DZ\sounds\environment\birds\Sakhal\Bird_crow_forest_17", 1}
        };
        volume = 0.9;
        range = 800;
        rangeCurve[] = {{0, 1.0}, {300, 0.8}, {600, 0.5}, {800, 0.0}};
    };

    class FE_Raven_SoundShader
    {
        samples[] =
        {
            {"DZ\sounds\environment\birds\Raven_1", 1},
            {"DZ\sounds\environment\birds\Raven_2", 1},
            {"DZ\sounds\environment\birds\Raven_3", 1},
            {"DZ\sounds\environment\birds\Raven_4", 1},
            {"DZ\sounds\environment\birds\Raven_5", 1},
            {"DZ\sounds\environment\birds\Raven_6", 1}
        };
        volume = 0.9;
        range = 800;
        rangeCurve[] = {{0, 1.0}, {300, 0.8}, {600, 0.5}, {800, 0.0}};
    };

    // Vanilla owl hoots from DZ\sounds\environment\birds
    class FE_Owl_SoundShader
    {
        samples[] =
        {
            {"DZ\sounds\environment\birds\Owl_1", 1},
            {"DZ\sounds\environment\birds\Owl_2", 1},
            {"DZ\sounds\environment\birds\Owl_3", 1},
            {"DZ\sounds\environment\birds\Owl_4", 1},
            {"DZ\sounds\environment\birds\Owl_5", 1},
            {"DZ\sounds\environment\birds\Owl_6", 1},
            {"DZ\sounds\environment\birds\Owl_7", 1},
            {"DZ\sounds\environment\birds\Owl_8", 1},
            {"DZ\sounds\environment\birds\Owl_9", 1},
            {"DZ\sounds\environment\birds\Owl_10", 1},
            {"DZ\sounds\environment\birds\Owl_11", 1},
            {"DZ\sounds\environment\birds\Owl_12", 1},
            {"DZ\sounds\environment\birds\Owl_13", 1},
            {"DZ\sounds\environment\birds\Owl_14", 1},
            {"DZ\sounds\environment\birds\Owl_15", 1},
            {"DZ\sounds\environment\birds\Owl_16", 1}
        };
        volume = 0.9;
        range = 400;
        rangeCurve[] = {{0, 1.0}, {200, 0.6}, {400, 0.0}};
    };

    // Vanilla wolf howls from DZ\sounds\ai\animals\wolf (howl and howls folders)
    class FE_Wolf_SoundShader
    {
        samples[] =
        {
            {"DZ\sounds\ai\animals\wolf\howl\howl_1", 1},
            {"DZ\sounds\ai\animals\wolf\howl\howl_2", 1},
            {"DZ\sounds\ai\animals\wolf\howl\howl_3", 1},
            {"DZ\sounds\ai\animals\wolf\howl\howl_4", 1},
            {"DZ\sounds\ai\animals\wolf\howl\howl_5", 1},
            {"DZ\sounds\ai\animals\wolf\howl\howl_6", 1},
            {"DZ\sounds\ai\animals\wolf\howl\howl_7", 1},
            {"DZ\sounds\ai\animals\wolf\howl\howl_8", 1},
            {"DZ\sounds\ai\animals\wolf\howls\howls_1", 1},
            {"DZ\sounds\ai\animals\wolf\howls\howls_2", 1},
            {"DZ\sounds\ai\animals\wolf\howls\howls_3", 1},
            {"DZ\sounds\ai\animals\wolf\howls\howls_4", 1},
            {"DZ\sounds\ai\animals\wolf\howls\howls_5", 1},
            {"DZ\sounds\ai\animals\wolf\howls\howls_6", 1},
            {"DZ\sounds\ai\animals\wolf\howls\howls_7", 1},
            {"DZ\sounds\ai\animals\wolf\howls\howls_8", 1}
        };
        volume = 1.0;
        range = 800;
        rangeCurve[] = {{0, 1.0}, {400, 0.6}, {800, 0.0}};
    };

    // Vanilla tree creak recordings (WindTreeCreakHeavy). Stand-in for a branch snap or tree fall, since the game has no dedicated tree-fall sample set
    class FE_Takeoff_SoundShader
    {
        samples[] =
        {
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_1", 1},
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_2", 1},
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_3", 1},
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_4", 1},
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_5", 1},
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_6", 1},
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_7", 1},
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_8", 1},
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_9", 1},
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_10", 1},
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_11", 1},
            {"DZ\sounds\environment\weather\winds\WindTreeCreakHeavy_12", 1}
        };
        volume = 0.8;
        range = 400;
        rangeCurve[] = {{0, 1.0}, {200, 0.6}, {400, 0.0}};
    };
};

class CfgSoundSets
{
    class FE_Crow_SoundSet
    {
        soundShaders[] = {"FE_Crow_SoundShader"};
        volumeFactor = 1.0;
        frequencyFactor = 1.0;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Crow_SoundSet_Low
    {
        soundShaders[] = {"FE_Crow_SoundShader"};
        volumeFactor = 0.85;
        frequencyFactor = 0.88;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Bush_SoundSet
    {
        soundShaders[] = {"FE_Bush_SoundShader"};
        volumeFactor = 1.0;
        frequencyFactor = 1.0;
        frequencyRandomizer = 0.15;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    // Walking snaps are quieter than running ones, so walking stays subtle
    class FE_StickSnapWalk_SoundSet
    {
        soundShaders[] = {"FE_StickSnap_SoundShader"};
        volumeFactor = 0.6;
        frequencyFactor = 1.0;
        frequencyRandomizer = 0.15;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_StickSnapRun_SoundSet
    {
        soundShaders[] = {"FE_StickSnap_SoundShader"};
        volumeFactor = 1.0;
        frequencyFactor = 1.0;
        frequencyRandomizer = 0.15;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Crow_SoundSet_High
    {
        soundShaders[] = {"FE_Crow_SoundShader"};
        volumeFactor = 1.1;
        frequencyFactor = 1.12;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_ForestCrow_SoundSet
    {
        soundShaders[] = {"FE_ForestCrow_SoundShader"};
        volumeFactor = 1.0;
        frequencyFactor = 1.0;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Chorus_SoundSet
    {
        soundShaders[] = {"FE_ForestCrow_SoundShader"};
        volumeFactor = 0.35;
        frequencyFactor = 1.2;
        frequencyRandomizer = 0.15;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Raven_SoundSet
    {
        soundShaders[] = {"FE_Raven_SoundShader"};
        volumeFactor = 1.0;
        frequencyFactor = 0.95;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Raven_SoundSet_Low
    {
        soundShaders[] = {"FE_Raven_SoundShader"};
        volumeFactor = 0.85;
        frequencyFactor = 0.86;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Raven_SoundSet_High
    {
        soundShaders[] = {"FE_Raven_SoundShader"};
        volumeFactor = 1.1;
        frequencyFactor = 1.04;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_ForestCrow_SoundSet_Low
    {
        soundShaders[] = {"FE_ForestCrow_SoundShader"};
        volumeFactor = 0.85;
        frequencyFactor = 0.9;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_ForestCrow_SoundSet_High
    {
        soundShaders[] = {"FE_ForestCrow_SoundShader"};
        volumeFactor = 1.1;
        frequencyFactor = 1.08;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Owl_SoundSet
    {
        soundShaders[] = {"FE_Owl_SoundShader"};
        volumeFactor = 1.0;
        frequencyFactor = 1.0;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Owl_SoundSet_Low
    {
        soundShaders[] = {"FE_Owl_SoundShader"};
        volumeFactor = 0.85;
        frequencyFactor = 0.92;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Owl_SoundSet_High
    {
        soundShaders[] = {"FE_Owl_SoundShader"};
        volumeFactor = 1.1;
        frequencyFactor = 1.06;
        frequencyRandomizer = 0.1;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Wolf_SoundSet
    {
        soundShaders[] = {"FE_Wolf_SoundShader"};
        volumeFactor = 1.0;
        frequencyFactor = 1.0;
        frequencyRandomizer = 0.05;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Wolf_SoundSet_Low
    {
        soundShaders[] = {"FE_Wolf_SoundShader"};
        volumeFactor = 0.85;
        frequencyFactor = 0.9;
        frequencyRandomizer = 0.05;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Wolf_SoundSet_High
    {
        soundShaders[] = {"FE_Wolf_SoundShader"};
        volumeFactor = 1.1;
        frequencyFactor = 1.05;
        frequencyRandomizer = 0.05;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
    class FE_Takeoff_SoundSet
    {
        soundShaders[] = {"FE_Takeoff_SoundShader"};
        volumeFactor = 0.7;
        frequencyFactor = 1.0;
        frequencyRandomizer = 0.15;
        spatial = 1;
        doppler = 0;
        loop = 0;
    };
};
