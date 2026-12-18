#pragma once

#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(LogShoehorn, Log, All);

enum class EShoehornPropertyAccess : uint8
{
	None = 0,
	Readable = 1,
	Writable = 2,
};

struct FShoehornPropertyRule
{
	EShoehornPropertyAccess Access = EShoehornPropertyAccess::None;
	bool bEdit = false; // sets CPF_Edit, clears CPF_EditConst
	FString WidenClassPath;
	TArray<FString> WidenCandidatePaths;
	TArray<FString> WidenSources;
	TArray<FString> RetypeCandidates;
	TArray<FString> RetypeSources;
	TSet<FString> SetFlags;
	TSet<FString> ClearFlags;
	TArray<FString> Sources;
};

struct FShoehornFunctionRule
{
	bool bCallable = false;
	bool bPure = false;
	bool bOverrideable = false;
	TMap<FString, TArray<FString>> WidenParamCandidates;
	TMap<FString, TArray<FString>> WidenParamSources;
	TSet<FString> SetFlags;
	TSet<FString> ClearFlags;
	TArray<FString> Sources;
};

struct FShoehornTypeRule
{
	bool bBlueprintType = false;
	bool bBlueprintable = false;
	TArray<FString> Sources;
};

struct FShoehornRuleSet
{
	// Keyed by canonicalized type path (e.g. "/Script/ProjectArco.House" or "/Game/UI/Foo.Foo_C")
	TMap<FString, TMap<FString, FShoehornPropertyRule>> Properties;
	TMap<FString, TMap<FString, FShoehornFunctionRule>> Functions;
	TMap<FString, FShoehornTypeRule> Types;
	TArray<FString> LoadedFiles;
	TArray<FString> ParseErrors;

	void Reset()
	{
		Properties.Reset();
		Functions.Reset();
		Types.Reset();
		LoadedFiles.Reset();
		ParseErrors.Reset();
	}

	bool IsEmpty() const
	{
		return Properties.Num() == 0 && Functions.Num() == 0 && Types.Num() == 0;
	}
};

struct FShoehornApplyStats
{
	int32 PropertiesApplied = 0;
	int32 FunctionsApplied = 0;
	int32 TypesApplied = 0;
	int32 NoOps = 0;
	int32 Warnings = 0;
	int32 Errors = 0;
};

namespace Shoehorn
{
	// Discover all shoehorn.jsonc files from UShoehornSettings
	TArray<FString> DiscoverConfigFiles();

	// Parse a single JSONC string and merge its rules monotonically into OutRuleSet
	bool ParseAndMergeJson(const FString& JsonText, const FString& SourceLabel, FShoehornRuleSet& OutRuleSet);

	// Load and merge all files from FilePaths
	FShoehornRuleSet LoadRuleSet(const TArray<FString>& FilePaths);

	// Apply all /Script/ rules and any already-loaded /Game/ rules.
	// AppliedKeys tracks rules already patched in this session so reloads do not trigger false no-op errors.
	FShoehornApplyStats ApplyRuleSet(const FShoehornRuleSet& RuleSet, TSet<FString>* AppliedKeys = nullptr);

	// Apply any rules matching a single newly-loaded UObject (e.g. UBlueprint or UBlueprintGeneratedClass)
	FShoehornApplyStats ApplyRulesToObject(const FShoehornRuleSet& RuleSet, UObject* LoadedObject, TSet<FString>* AppliedKeys = nullptr);

	// Resolve the most general ancestor among CandidatePaths (returns empty string if incompatible)
	UClass* ResolveWidestCommonAncestor(
		UClass* OriginalClass,
		const TArray<FString>& CandidatePaths,
		const TArray<FString>& Sources,
		const FString& ContextLabel,
		FString& OutError);
}
