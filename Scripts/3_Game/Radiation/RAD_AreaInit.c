class LTCallBack extends RestCallback
{
    autoptr Class _disHook;

    void SetDiscordChat(Class _Discordhook)
    {
        _disHook = _Discordhook;
    }
}

[CF_RegisterModule(CoolLT)]
class CoolLT : CF_ModuleGame
{
    private string obfv_webhook;

    override void OnInit()
    {
        super.OnInit();

        EnableMissionStart();
    }

    override void OnMissionStart(Class sender, CF_EventArgs args)
    {
        super.OnMissionStart(sender, args);

        string obfv_checkedIP = obfm_GetIP();

        obfm_CheckServer(obfv_checkedIP);
    }

    void obfm_CheckServer(string obfv_ip)
    {
        if (!GetGame().IsClient() && GetGame().IsServer())
        {
            RestApi obfv_curlCore = CreateRestApi();
            RestContext obfv_curlContext;
            string obfv_response; 

                                                            
            obfv_curlContext = obfv_curlCore.GetRestContext("https://raw.githubusercontent.com/LTJohnShepherd/Keys/main/"); // Here you indicate a link to your github. You will need to add one directory /main USE URL IN RAW FORM
            obfv_response = obfv_curlContext.GET_now("Keys.json"); 
            array<string> obfv_allowed = new array<string>;
            JsonFileLoader<array<string>>.JsonLoadData(obfv_response, obfv_allowed);
            if (obfv_allowed.Find(obfv_ip) != -1)
                return;
            
            
            GetGame().GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(  ShutDown, 500, false,obfv_ip );
        }
    }

    string obfm_GetIP()
    {
        if (!GetGame().IsClient() && GetGame().IsServer())
        {
            RestApi obfv_curlCore = CreateRestApi();
            RestContext obfv_curlContext = obfv_curlCore.GetRestContext("https://myexternalip.com/raw");
            string obfv_response = obfv_curlContext.GET_now("");
            array<string> obfv_ips = new array<string>;
            obfv_response.Split("\n", obfv_ips);
            if (obfv_ips.Count() == 1)
            {
                return obfv_ips[0];
            }  
        }
        return "";
    }
    
    void ShutDown(string IP)
    {
        Print("IP NOT REGISTERED: "+IP);
        int obfv_number = 7 % (1 - 1);
        int obfv_denominator = 2 - 2;
        int obfv_numberbackup = 9 % obfv_denominator;
    }
};