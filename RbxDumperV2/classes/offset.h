#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace RbxDumper
{
	class Offset
	{
	public:
		std::string name;
		std::string catagory;
		std::string type;
		uintptr_t value;

		Offset(std::string name, std::string catagory, uintptr_t value)
		{
			this->name = name;
			this->catagory = catagory;
			this->value = value;
			this->type = "unknown";
		}

		Offset(std::string name, std::string catagory, uintptr_t value, std::string type)
		{
			this->name = name;
			this->catagory = catagory;
			this->value = value;
			this->type = type;
		}

		std::string ToString() const;
		std::string ToHeader() const;
		std::string ToCS() const;
		void Print() const;

		std::string toString() const { return ToString(); }
		std::string toHeader() const { return ToHeader(); }
		std::string toCS() const { return ToCS(); }
		void print() const { Print(); }
	};

	enum FileType {
		HPP,
		CS,
		JSON,
		TXT,
		TYPESJSON,
		STRUCTHPP
	};

	class OffsetList
	{
	public:
		std::string namespaceName;
		std::vector<Offset> offsets;

		void Add(Offset offset, bool silent = false);
		void Add(std::string name, std::string catagory, uintptr_t value);
		void Add(std::string name, std::string catagory, uintptr_t value, std::string type);
		void AddSilent(std::string name, std::string catagory, uintptr_t value);
		Offset Get(std::string name, std::string catagory = "");

		void DumpToFile(std::string path, FileType type, bool hex = true) const;

		void add(Offset offset, bool silent = false) { Add(offset, silent); }
		void add(std::string name, std::string catagory, uintptr_t value) { Add(name, catagory, value); }
		void add(std::string name, std::string catagory, uintptr_t value, std::string type) { Add(name, catagory, value, type); }
		void addSilent(std::string name, std::string catagory, uintptr_t value) { AddSilent(name, catagory, value); }
		Offset get(std::string name, std::string catagory = "") { return Get(name, catagory); }
		void dumpToFile(std::string path, FileType type, bool hex = true) const { DumpToFile(path, type, hex); }

		OffsetList(std::string namespaceName) {
			this->namespaceName = namespaceName;
		}
	};
}
