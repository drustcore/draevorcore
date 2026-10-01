////////////////////////////////////////////////////////////////////////////////
//
// bnetaccount console command - creates a Battle.net account (battlenet_accounts)
// plus one linked game account, for use with the ported bnetserver auth system.
//
////////////////////////////////////////////////////////////////////////////////

/* ScriptData
Name: bnetaccount_commandscript
%Complete: 100
Comment: .bnetaccount create command for the Battle.net authentication system
Category: commandscripts
EndScriptData */

#include "ScriptMgr.h"
#include "AccountMgr.h"
#include "Chat.h"
#include "DatabaseEnv.h"
#include "Cryptography/BigNumber.h"
#include "Util.h"
#include <algorithm>
#include <chrono>
#include <thread>

class bnetaccount_commandscript : public CommandScript
{
public:
    bnetaccount_commandscript() : CommandScript("bnetaccount_commandscript") { }

    ChatCommand* GetCommands() const
    {
        static ChatCommand bnetAccountCommandTable[] =
        {
            { "create",         SEC_CONSOLE,        true,  &HandleBnetAccountCreateCommand,   "", NULL },
            { NULL,             SEC_PLAYER,         false, NULL,                              "", NULL }
        };
        static ChatCommand commandTable[] =
        {
            { "bnetaccount",    SEC_CONSOLE,        true,  NULL,     "", bnetAccountCommandTable },
            { NULL,             SEC_PLAYER,         false, NULL,                     "", NULL }
        };
        return commandTable;
    }

    // .bnetaccount create <email> <password>
    // Creates a battlenet_accounts row plus one linked game account
    // (username "<bnetAccountId>#1"). The SRP v/s fields are left empty on
    // purpose - Battlenet::Session::_SetVSFields() bootstraps them from
    // sha_pass_hash automatically on the account's first successful login.
    static bool HandleBnetAccountCreateCommand(ChatHandler* handler, char const* args)
    {
        if (!*args)
            return false;

        char* accountName = strtok((char*)args, " ");
        char* password = strtok(NULL, " ");
        if (!accountName || !password)
            return false;

        if (!strchr(accountName, '@'))
        {
            handler->SendSysMessage(LANG_ACCOUNT_INVALID_BNET_NAME);
            handler->SetSentErrorMessage(true);
            return false;
        }

        std::string email(accountName);
        std::transform(email.begin(), email.end(), email.begin(), ::toupper);

        std::string escapedEmail(email);
        LoginDatabase.EscapeString(escapedEmail);

        QueryResult existing = LoginDatabase.PQuery("SELECT id FROM battlenet_accounts WHERE email = '%s'", escapedEmail.c_str());
        if (existing)
        {
            handler->SendSysMessage(LANG_ACCOUNT_ALREADY_EXIST);
            handler->SetSentErrorMessage(true);
            return false;
        }

        // The real client uppercases the password before hashing it for the
        // Battle.net SRP exchange (see reference BattlenetAccountMgr::
        // CreateBattlenetAccount's Utf8ToUpperOnlyLatin(password) call) - if we
        // don't match that here, the stored sha_pass_hash (and everything the
        // SRP v/s bootstrap derives from it) never matches what the client
        // proves, and every login attempt fails regardless of password typed.
        std::string upperPassword(password);
        std::transform(upperPassword.begin(), upperPassword.end(), upperPassword.begin(), ::toupper);

        std::string passHash = AccountMgr::CalculateShaPassHash(email, upperPassword);
        std::string escapedHash(passHash);
        LoginDatabase.EscapeString(escapedHash);

        // Must be synchronous: PExecute() only enqueues the insert for the async
        // worker thread, so an immediate SELECT on the line below can race it and
        // run before the row is committed, spuriously hitting the SQL-error branch.
        LoginDatabase.DirectPExecute("INSERT INTO battlenet_accounts (email, sha_pass_hash) VALUES ('%s', '%s')", escapedEmail.c_str(), escapedHash.c_str());

        QueryResult idResult = LoginDatabase.PQuery("SELECT id FROM battlenet_accounts WHERE email = '%s'", escapedEmail.c_str());
        if (!idResult)
        {
            handler->PSendSysMessage(LANG_ACCOUNT_NOT_CREATED_SQL_ERROR, accountName);
            handler->SetSentErrorMessage(true);
            return false;
        }

        uint32 bnetAccountId = idResult->Fetch()->GetUInt32();
        std::string gameAccountName = std::to_string(bnetAccountId) + "#1";

        // Game accounts linked to a Battle.net account are never logged into
        // directly via the legacy SRP path, so a random throwaway password is
        // sufficient here - matches the approach used for gameaccountcreate
        // upstream. MAX_PASS_STR is 16, so keep well under that.
        BigNumber randPassword;
        randPassword.SetRand(8 * 6);
        std::string randPasswordHex = ByteArrayToHexStr(randPassword.AsByteArray(), randPassword.GetNumBytes());

        AccountOpResult result = AccountMgr::CreateAccount(gameAccountName, randPasswordHex);
        if (result != AOR_OK)
        {
            switch (result)
            {
                case AOR_NAME_TOO_LONG:
                    handler->SendSysMessage(LANG_ACCOUNT_TOO_LONG);
                    break;
                case AOR_NAME_ALREDY_EXIST:
                    handler->SendSysMessage(LANG_ACCOUNT_ALREADY_EXIST);
                    break;
                case AOR_PASS_TOO_LONG:
                    handler->SendSysMessage(LANG_PASSWORD_TOO_LONG);
                    break;
                default:
                    handler->PSendSysMessage(LANG_ACCOUNT_NOT_CREATED, gameAccountName.c_str());
                    break;
            }
            handler->SetSentErrorMessage(true);
            return false;
        }

        // AccountMgr::CreateAccount() queues its own INSERT asynchronously, so the
        // new account row may not be visible yet. Poll briefly for it instead of
        // racing an UPDATE against it - a 0-row UPDATE doesn't error, it just
        // silently fails to link the account, which is exactly what happened here.
        uint32 gameAccountId = 0;
        for (int attempt = 0; attempt < 20 && !gameAccountId; ++attempt)
        {
            QueryResult accResult = LoginDatabase.PQuery("SELECT id FROM account WHERE username = '%s'", gameAccountName.c_str());
            if (accResult)
                gameAccountId = accResult->Fetch()->GetUInt32();
            else
                std::this_thread::sleep_for(std::chrono::milliseconds(25));
        }

        if (!gameAccountId)
        {
            handler->PSendSysMessage(LANG_ACCOUNT_NOT_CREATED, gameAccountName.c_str());
            handler->SetSentErrorMessage(true);
            return false;
        }

        LoginDatabase.DirectPExecute("UPDATE account SET battlenet_account = %u, battlenet_index = 1, email = '%s', reg_mail = '%s' WHERE id = %u",
            bnetAccountId, escapedEmail.c_str(), escapedEmail.c_str(), gameAccountId);

        handler->PSendSysMessage(LANG_ACCOUNT_CREATED, accountName);
        handler->PSendSysMessage("Linked game account: %s", gameAccountName.c_str());
        return true;
    }
};

void AddSC_bnetaccount_commandscript()
{
    new bnetaccount_commandscript();
}
