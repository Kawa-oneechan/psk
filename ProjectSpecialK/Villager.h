#pragma once
#include "engine/Model.h"
#include "engine/Tickable.h"
#include "Person.h"
#include "Animator.h"
#include "Species.h"
#include "Traits.h"
#include "Item.h"
#include "Types.h"
#include "Scriptable.h"

class Villager : public NameableThing
{
private:
	std::weak_ptr<class VillagerInstance> _instance;

protected:
	SpeciesP _species{ nullptr };
	bool _isSpecial{ false };

public:
	PersonalityP personality{ nullptr };
	glm::vec4 NameTag[2]{};
	Gender Gender{ Gender::BEnby };

	Species* Species();
	std::string SpeciesName();

	bool IsSpecial() const { return _isSpecial; }

	Villager() = default;
	explicit Villager(jsonObject& value, const std::string& filename = "");
	virtual std::shared_ptr<class VillagerInstance> Instantiate();
	bool IsInstantiated() const { return !_instance.expired(); }

	//kill copies
	Villager(const Villager&) = delete;
	Villager& operator = (const Villager&) = delete;
	//move instead
	Villager(Villager&&) = default;
	Villager& operator = (Villager&&) = default;

};

using VillagerP = std::shared_ptr<Villager>;

class VillagerMemory
{
public:
	std::string _customCatchphrase;
	std::string _customNickname;

	unsigned char _flags[255]{ 0 };
	unsigned char _memories[255]{ 0 };

	std::vector<InventoryItemP> Items;
	std::vector<InventoryItemP> Clothing;
};

using VillagerMemoryP = std::shared_ptr<VillagerMemory>;

class VillagerInstance : public Villager, public Person, public Scriptable
{
private:
	//ModelP _model, _clothingModel, _accessoryModel;
	ModelP _accessoryModel;

	bool _customModel{ false };
	bool _customMuzzle{ false };
	bool _customAccessory{ false };
	bool _accessoryFixed{ false };
	bool _hasCapViz{ true };

	enum class AccessoryType
	{
		None, Body, Cap, Glass, GlassAlpha, BodyCap
	};
	AccessoryType _accessoryType{ AccessoryType::None };

	static const int _maxFurnitureItems = 8 * 4;
	static const int _maxClothes = 8 * 3;
	
	VillagerMemoryP memory;

	void DeleteAllThings();

	using Villager::Instantiate;

public:
#ifdef DEBUG
	void ReloadTextures();
#endif

	std::string RefCatchphrase;

	int personalitySubtype{ 0 };
	HobbyP hobby{ nullptr };

	std::string umbrellaID;
	std::string photoID;
	std::string portraitID;
	std::string defaultClothingID;
	std::string rainCoatID;
	std::string rainHatID;

	Texture* Icon{ nullptr };

	const bool IsManifest() const { return !(!memory); }

	VillagerInstance() = delete;
	explicit VillagerInstance(const Villager* origin);
	void LoadModel();
	ModelP Model();
	std::string Catchphrase() const;
	std::string Catchphrase(const std::string& newPhrase);
	std::string Nickname() const;
	std::string Nickname(const std::string& newNickname);

	void Draw(float dt) override;
	bool Tick(float dt) override;

	void Depart();

	int PickSNPCOutfit(sol::object a);

	void PickClothing();

	bool GiveItem(InventoryItemP item);

	void Serialize(jsonObject& target);
	void Deserialize(jsonObject& source);

	//kill copies
	VillagerInstance(const VillagerInstance&) = delete;
	VillagerInstance& operator = (const VillagerInstance&) = delete;
	//move instead
	VillagerInstance(VillagerInstance&&) = default;
	VillagerInstance& operator = (VillagerInstance&&) = default;

	InventoryItem* Clothing() { return _clothesItems[0].get(); };

	//bool Mutex{ false };
	//ScriptRunnerP scriptRunner;
	bool MyMutex{ false };
	void TestScript();
};

using VillagerInstanceP = std::shared_ptr<VillagerInstance>;
