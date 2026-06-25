#pragma once
#include <pch.h>

template<typename T>
class SnapshotSet {
	std::atomic<int> version = 0;
	std::atomic<std::shared_ptr<std::set<T>>> data;
public:

	SnapshotSet(){
		data.store(std::make_shared<std::set<T>>());
	}
	~SnapshotSet() = default;

	const std::shared_ptr<std::set<T>>& Get() const {
		return data.load();
	}

	void Insert(const T& value) {
		auto old = data.load();
		auto newData = std::make_shared<std::set<T>>(*old);
		newData->insert(value);
		data.store(newData);
		version++;
	}

	int Version() const { return version.load(); }
};

template<typename HASH, typename T, typename... Args>
class SnapshotMap {
	std::atomic<int> version = 0;
	std::atomic<std::shared_ptr<std::map<HASH,T>>> data;
public:

	SnapshotMap() {
		data.store(std::make_shared<std::map<HASH, T>>());
	}
	~SnapshotMap() = default;

	const std::shared_ptr<std::map<HASH, T>>& Get() const {
		return data.load();
	}

	void Insert(const HASH& hash, const T& value) {
		auto old = data.load();
		auto newData = std::make_shared<std::map<HASH, T>>(*old);
		(*newData)[hash] = value;
		data.store(newData);
		version++;
	}

	/*void ModifyObject(const Hash& hash, Args... args) {
		auto old = data.load();
		auto newData = std::shared_ptr<std::map<HASH, T>>(*old);
		newData[hash].
	}*/

	int Version() const { return version.load(); }
};
