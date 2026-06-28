#pragma once
#include <pch.h>

template<typename T>
class SnapshotSet {
	std::atomic<int> version = 0;
	std::atomic<std::shared_ptr<std::unordered_set<T>>> data;
public:

	SnapshotSet() {
		data.store(std::make_shared<std::unordered_set<T>>());
	}
	~SnapshotSet() = default;

	std::shared_ptr<std::unordered_set<T>> Get() const {
		return data.load();
	}

	void Insert(const T& value) {
		auto old = data.load();
		auto newData = std::make_shared<std::unordered_set<T>>(*old);
		newData->insert(value);
		data.store(newData);
		version++;
	}

	void Erase(const T& value) {
		auto old = data.load();
		auto newData = std::make_shared<std::unordered_set<T>>(*old);
		newData->erase(value);
		data.store(newData);
		version++;
	}

	void Publish(std::unordered_set<T>&& newData) {
		auto ptr = std::make_shared<std::unordered_set<T>>(std::move(newData));
		data.store(ptr);
		version++;
	}

	int Version() const { return version.load(); }
};

template<typename HASH, typename T, typename... Args>
class SnapshotMap {
	std::atomic<int> version = 0;
	std::atomic<std::shared_ptr<std::unordered_map<HASH, T>>> data;
public:

	SnapshotMap() {
		data.store(std::make_shared<std::unordered_map<HASH, T>>());
	}
	~SnapshotMap() = default;

	std::shared_ptr<std::unordered_map<HASH, T>> Get() const {
		return data.load();
	}

	void Insert(const HASH& hash, const T& value) {
		auto old = data.load();
		auto newData = std::make_shared<std::unordered_map<HASH, T>>(*old);
		(*newData)[hash] = value;
		data.store(newData);
		version++;
	}

	void Erase(const HASH& hash) {
		auto old = data.load();
		auto newData = std::make_shared<std::unordered_map<HASH, T>>(*old);
		newData->erase(hash);
		data.store(newData);
		version++;
	}

	void Publish(std::unordered_map<HASH, T>&& newData) {
		auto ptr = std::make_shared<std::unordered_map<HASH, T>>(std::move(newData));
		data.store(ptr);
		version++;
	}

	int Version() const { return version.load(); }
};
