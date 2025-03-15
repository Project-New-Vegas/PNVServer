class PnvServerSkillSystemLogger
{
    static void Log(string message)
    {
        Print(string.Format("[SkillSystem] %1", message));
    }
}