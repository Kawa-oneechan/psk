#include <ctime>
#include "engine/TextUtils.h"
#include "engine/Utilities.h"
#include "engine/Console.h"
#include "Database.h"
#include "Town.h"
#include "NookCode.h"
#include "Scoring.h"
#include "Utilities.h"
#include "Player.h"

#include <stb_image.h>
#include <stb_image_write.h>

void TestScaler()
{
	const int target = 4;

	int imgWidth, imgHeight, channels;
	size_t vfsSize = 0;
	auto vfsData = VFS::ReadData("test-1.png", &vfsSize);
	unsigned char* src = stbi_load_from_memory(reinterpret_cast<unsigned char*>(vfsData.get()), (int)vfsSize, &imgWidth, &imgHeight, &channels, 0);
	
	auto dst = ScaleImage(src, imgWidth, imgHeight, channels, 4);

	stbi_flip_vertically_on_write(1);
	stbi_write_png("scale2x.png", imgWidth * target, imgHeight * target, channels, dst, (imgWidth * target) * channels);
	
	delete dst;
	stbi_image_free(src);
}

extern int articlePlease;

void TestVillagerGetting()
{
	auto farrahBase = Database::Find<Villager>("psk:cat00", villagers);
	//farrah = Database::Find<Villager>(0xEF4A26F4, &villagers);
	if (!farrahBase)
	{
		conprint(2, "Could not find Farrah. Check the logs.");
		return;
	}

	auto farrah = new VillagerInstance(farrahBase);

	farrah->defaultClothingID = "acnh:fronttietee/red";

	conprint(0, "Villager getting test: {}, a {}, birthday on {}.", farrah->Name(), StripBJTS(farrah->SpeciesName()), farrah->Birthday());
	articlePlease = 0;
	conprint(0, "Default clothing: {}", farrah->defaultClothingID);
	conprint(0, "Portrait: {}", farrah->portraitID);
	//conprint(0, "Manifesting...");
	//farrah->Manifest();
	conprint(0, "Current clothing: {}", farrah->Clothing()->FullName());
	//farrah->Depart();

	//Deliberately fail. Should pick the default clothes.
	farrah->PickClothing();

	delete farrah;
}

void TestInventorySystems()
{
	thePlayer.GiveItem(std::make_shared<InventoryItem>("acnh:snowysweater/black"));
	thePlayer.GiveItem(std::make_shared<InventoryItem>("acnh:pleatherskirt"));
	thePlayer.GiveItem(std::make_shared<InventoryItem>("acnh:flipflops/pink"));
	thePlayer.GiveItem(std::make_shared<InventoryItem>("acnh:fronttietee/red"));
	thePlayer.GiveItem(std::make_shared<InventoryItem>("acnh:denimcutoffs/navyblue"));
	thePlayer.GiveItem(std::make_shared<InventoryItem>("acnh:palatialtankdress"));

	auto testItem1 = thePlayer.OnHand[1];
	thePlayer.Store(testItem1);
	thePlayer.Retrieve(testItem1);

	conprint(0, "------Initial------");
	for (auto const& i : thePlayer.OnHand)
		conprint(0, "{} ", i != nullptr ? '[' + i->Name() + ']' : "*");

	conprint(0, "------Remove flipflops------");
	thePlayer.RemoveItem(2);
	for (auto const& i : thePlayer.OnHand)
		conprint(0, "{} ", i != nullptr ? '[' + i->Name() + ']' : "*");

	conprint(0, "------Switch #3 and #5------");
	thePlayer.SwapItems(3, 5);
	for (auto const& i : thePlayer.OnHand)
		conprint(0, "{} ", i != nullptr ? '[' + i->Name() + ']' : "*");

	conprint(0, "------Put #3 in storage-----");
	thePlayer.Store(3);
	for (auto const& i : thePlayer.OnHand)
		conprint(0, "{} ", i != nullptr ? '[' + i->Name() + ']' : "*");
	conprint(0, "****");
	for (auto const& i : thePlayer.Storage)
		conprint(0, "{} ", i != nullptr ? '[' + i->Name() + ']' : "*");
	conprint(0, "----Take #3 from storage----");
	thePlayer.Retrieve(0);
	for (auto const& i : thePlayer.OnHand)
		conprint(0, "{} ", i != nullptr ? '[' + i->Name() + ']' : "*");
	conprint(0, "****");
	for (auto const& i : thePlayer.Storage)
		conprint(0, "{} ", i != nullptr ? '[' + i->Name() + ']' : "*");

	conprint(0, "------------");
}

void RunTests()
{
	//GetLetterScore(u8"Hello friend Bob. How are you? See ya!"); //should be 101, matches Hunter R's tool.
	//GetLetterScore(u8"こんにちは、ボブさん。元気ですか？またね！", true); //should be 40, Hunter R's tool doesn't support non-US.
	//GetLetterScore("L!L!L!L!L!L! L!L!L!L!L!L!L! L!L!L!L!L!L!L! L!L!L!L!L!L! L!L!L!L!L!L!L! L!L!L!L!L!L!L!L!L!L!L!L! L!L!L!L!L!L!L!L!L! L!L!L!L! L!L!L!L! L!L!L! L!L!L! L!L!L!"); //should be 710, Hunter R says 746.
	//GetLetterScore("!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i!i"); //should be -820, Hunter R says -807
	//GetLetterScore("Welcome to Rokoko!\nI'm happy you are here!\nYou are amazing. You are wonderful! Please reply...", false); //should be 75 (12*100/16), ignoring the town name check.

	auto testLine = "<ws:?:greeting> What's new?";
	auto result = PreprocessBJTS(testLine); //-V808 yes yes I know
	conprint(0, "RunTests: PreprocessBJTS says \"{}\"", result);

	{
		hash item = 0xD25C790C;
		int variant = 1;
		int pattern = 2;
		auto nookCode = NookCode::Encode(item, variant, pattern);

		if (nookCode != "UDQFUUHNIX")
			conprint(2, "RunTests: NookCode expected result \"UDQFUUHNIX\" but got \"{}\".", nookCode);

		item = (hash)-1; variant = -1; pattern = -1;
		NookCode::Decode(nookCode, item, variant, pattern);

		if (item != 0xD25C790C || variant != 1 || pattern != 2)
			conprint(2, "RunTests: NookCode expected results 0xD25C790C 1 2 but got {:08X} {} {}.", item, variant, pattern);

		NookCode::Decode("=========", item, variant, pattern);
		item = (hash)-2; variant = 0xFF, pattern = 0xFF;
		nookCode = NookCode::Encode(item, variant, pattern);
	}

	/*
	{
		using T = decltype(town);
		if (std::is_same<T, std::shared_ptr<Town>>())
			conprint(0, "town is a Town, yeah.");
		if (std::is_same<T, std::shared_ptr<Map>>())
			conprint(0, "town is a Map.");
		if (std::is_same<T, std::shared_ptr<Player>>())
			conprint(0, "town is a Player?!");
	}
	*/

	std::string toLowerTest = u8"Tendō Akane!";
	StringToLower(toLowerTest);
	conprint(0, "RunTests: case folding: {}", toLowerTest);
	StringToUpper(toLowerTest);
	conprint(0, "RunTests: case folding: {}", toLowerTest);

	//test texture re-use
	//auto textureCacheTest = Texture("ui/panels.png");

	TestInventorySystems();
	TestVillagerGetting();

	char ascTime[256] = { 0 };
	auto thanksGiving = GetNthWeekdayOfMonth(10, 4, 4);
	asctime_s(ascTime, thanksGiving);
	auto blackFriday = GetNthWeekdayOfMonth(10, 5, 4);
	asctime_s(ascTime, blackFriday);

	auto town = root.GetChild<Town>();
	conprint(0, u8"Elevation test: the tile at tile 4×4 is elevation {}.", town->GetHeight(4t, 4t));
	conprint(0, u8"Elevation test: the tile at point 0.5×0.5 is elevation {}.", town->GetHeight(glm::vec3(0.50, 0.50, 10)));
	//town.GenerateNew(nullptr, 2, 2);
	//conprint(0, u8"Elevation test: on a new blank map, the tile at point 0.5×0.5 is elevation {}.", town.GetHeight(glm::vec3(0.50, 0.50, 10)));
	
	/*
	town->Load();
	int i = town->GetFlag("test:numTimesRan", 0);
	i++;
	town->SetFlag("test:numTimesRan", i);
	town->Save();
	*/

	return;
}
