#include "engine/Console.h"
#include "engine/Random.h"
#include "engine/CrcUtils.h"
#include "engine/CrcUtils.h"
#include "Types.h"
#include "Database.h"
#include "DialogueBox.h"
#include "Player.h"
#include "MusicManager.h"
#include "Utilities.h"
#include "NookCode.h"

namespace Scripting
{
	sol::state* Sol{ nullptr };

	static void CCmdLua(const jsonArray& args);

	void Setup()
	{
		Sol = new sol::state();

		Sol->open_libraries(sol::lib::base, sol::lib::coroutine, sol::lib::string, sol::lib::math, sol::lib::debug);

		//Remove some base stuff
		(*Sol)["dofile"] = nullptr;
		(*Sol)["load"] = nullptr;
		(*Sol)["loadfile"] = nullptr;
		(*Sol)["loadstring"] = nullptr;
		(*Sol)["getlocal"] = (*Sol)["debug"]["getlocal"];
		(*Sol)["debug"] = nullptr;

		(*Sol)["print"] = [&](sol::variadic_args va)
		{
			console->Print(0, va[0]);
		};

		(*Sol)["dialogue"] = sol::yielding([&](sol::variadic_args va)
		{
			VillagerP speaker = nullptr;
			int style = 0;
			std::string line;
			switch (va.size())
			{
			case 0:
				line = "[[Forgot to specify a line]]";
				break;
			case 1:
				line = va[0].as<std::string>();
				break;
			case 2:
				line = va[0].as<std::string>();
				if (va[1].is<int>())
					style = va[1].as<int>();
				else
				{
					if (va[1].is<VillagerP>())
						speaker = va[1].as<VillagerP>();
					else if (va[1].is<std::string>())
						speaker = Database::Find<Villager>(va[1].as<std::string>(), villagers);
					style = va[2].as<int>(); //BUG: won't ever happen.
				}
				break;
			}

			auto dlgBox = root.GetChild<DialogueBox>();
			if (dlgBox->Mutex != nullptr)
				*dlgBox->Mutex = true;
			dlgBox->Text(line, style);

			if (console->visible)
				console->Close();
		});

		(*Sol).new_usertype<Player>(
			"__Player",
			"Name", sol::readonly(&Player::Name),
			"Gender", &Player::Gender,
			"Bells", &Player::Bells
		);
		(*Sol)["__Player"]["HasInventoryRoom"] = [&]() { return  thePlayer.HasInventoryRoom(); };
		(*Sol)["__Player"]["SwapItems"] = [&](int from, int to) { thePlayer.SwapItems(from, to); };
		(*Sol)["__Player"]["RemoveItem"] = [&](int slot) { thePlayer.RemoveItem(slot); };
		(*Sol)["__Player"]["ConsumeItem"] = [&](int slot) { thePlayer.ConsumeItem(slot); };
		(*Sol)["player"] = &thePlayer;

		(*Sol).new_usertype<Villager>(
			"__Villager",
			"Name", sol::property(&Villager::Name),
			"Species", &Villager::Species
		);
		(*Sol)["getVillager"] = [](sol::variadic_args va)
		{
			if (va.size() == 1)
			{
				VillagerP ret = nullptr;
				if (va[0].is<int>())
					ret = Database::Find(va[0].as<int>(), villagers);
				else if (va[0].is<std::string>())
					ret = Database::Find(va[0].as<std::string>(), villagers);
				if (!ret)
					conprint(1, "getVillager: could not find villager {}", va[0].as<std::string>());
				return ret;
			}
			conprint(1, "getVillager needs one argument, a hash or an ID.");
			return (VillagerP)nullptr;
		};
		
		(*Sol).new_usertype<VillagerInstance>(
			"__VillagerInstance",
			"Name", sol::property(&VillagerInstance::Name),
			"Species", &VillagerInstance::Species,
			"Test", &VillagerInstance::TestScript
			);
		(*Sol)["__VillagerInstance"]["PickSpecialOutfit"] = &VillagerInstance::PickSNPCOutfit;
		(*Sol)["getVillagerInstance"] = [](sol::variadic_args va)
		{
			if (va.size() == 1)
			{
				VillagerP ret = nullptr;
				if (va[0].is<int>())
					ret = Database::Find(va[0].as<int>(), villagers);
				else if (va[0].is<std::string>())
					ret = Database::Find(va[0].as<std::string>(), villagers);
				if (!ret)
					conprint(1, "getVillagerInstance: could not find villager {}", va[0].as<std::string>());
				return std::make_shared<VillagerInstance>(ret);
			}
			conprint(1, "getVillagerInstance needs one argument, a hash or an ID.");
			return (VillagerInstanceP)nullptr;
		};
		
		(*Sol)["getItem"] = [](sol::variadic_args va)
		{
			if (va.size() == 1)
			{
				ItemP ret = nullptr;
				if (va[0].is<int>())
					ret = Database::Find(va[0].as<int>(), items);
				else if (va[0].is<std::string>())
					ret = Database::Find(va[0].as<std::string>(), items);
				if (!ret)
					conprint(1, "getItem: could not find item {}", va[0].as<std::string>());
				return ret;
			}
			conprint(1, "getItem needs one argument, a hash or an ID.");
			return (ItemP)nullptr;
		};

		(*Sol)["music"] = [](sol::variadic_args va)
		{
			auto musicManager = root.GetChild<MusicManager>();
			if (va.size() == 1)
				musicManager->Play(va[0].as<std::string>());
			else if (va.size() == 2)
				musicManager->Play(va[0].as<std::string>(), va[1].as<bool>());
			console->Close();
		};

		(*Sol)["decodeNookCode"] = [&](const std::string& code)
		{
			hash itemHash;
			int variant, pattern;
			(*Sol)["nookName"] = "XXX";
			NookCode::Decode(code, itemHash, variant, pattern);
			if (itemHash == (hash)-1)
				return std::make_tuple(0, std::string("XXX")); //Invalid characters in NookCode.
			if (itemHash == (hash)-2)
				return std::make_tuple(1, std::string("!!!")); //Checksum mismatch.
			//See if this identifies an item (despite the itemHash name)
			{
				auto item = Database::Find(itemHash, items);
				if (item)
				{
					//TODO: check if we already have this item.
					//TODO: put this item in the delivery queue for tomorrow
					return std::make_tuple(3, std::string(item->Name()));
				}
			}
			{
				auto villager = Database::Find(itemHash, villagers);
				if (villager)
				{
					//TODO: check if this villager already lives here.
					//TODO: put this villager on the move-in queue
					return std::make_tuple(5, std::string(villager->Name()));
				}
			}
			return std::make_tuple(2, std::string("???")); //Valid NookCode, but unknown hash.
		};

		(*Sol)["getRandomVillager"] = [](sol::variadic_args va)
		{
			hash thisPersonality = 0;
			hash notThisVillager = 0;
			if (va.size() == 1)
			{
				if (va[0].is<int>())
					thisPersonality = (hash)(va[0].as<int>());
				else
					thisPersonality = GetCRC(va[0].as<std::string>());
			}
			if (va.size() == 2)
			{
				if (va[1].is<int>())
					notThisVillager = (hash)(va[1].as<int>());
				else
					notThisVillager = GetCRC(va[1].as<std::string>());
			}

			if (thisPersonality == 0)
			{
				int attempts = 100;
				while (attempts-- > 0)
				{
					auto ret = villagers[Random::GetInt((int)villagers.size())];
					if (ret->Hash != notThisVillager)
						return ret;
				}
				return (VillagerP)nullptr;
			}

			std::vector<hash> potentials;
			potentials.reserve(50);
			for (const auto& v : villagers)
			{
				if (v->personality->Hash == thisPersonality && v->Hash != notThisVillager)
					potentials.push_back(v->Hash);
			}
			if (potentials.size() == 0)
				return (VillagerP)nullptr;
			return Database::Find(potentials[Random::GetInt((int)potentials.size())], villagers);
		};

		console->RegisterCCmd("lua", CCmdLua, true);
	}

	bool Conditional(const std::string& expression)
	{
		return Sol->script(fmt::format("return ({})", expression));
	}

	std::string BJTS(const std::string& code, const std::vector<std::string>& args)
	{
		(*Sol)["bjts"] = args;
		auto ret = Sol->script(code).get<std::string>();
		(*Sol)["bjts"] = nullptr;
		return ret;
	}

	static void CCmdLua(const jsonArray& args)
	{
		try
		{
			Sol->script(args[0].as_string());
		}
		catch (sol::error& e)
		{
			std::string what = e.what();
			if (what.find("attempt to yield from outside a coroutine") != std::string::npos)
				return; //Accept this silently.
			else
				conprint(1, "Error: {}", what);
		}
	}
}
