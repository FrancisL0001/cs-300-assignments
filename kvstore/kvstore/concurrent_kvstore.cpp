#include "concurrent_kvstore.hpp"

#include <mutex>
#include <optional>

bool ConcurrentKvStore::Get(const GetRequest* req, GetResponse* res) {
  // TODO (Part A, Step 3 and Step 4): Implement!

  auto bucket = store.bucket(req->key);
  std::shared_lock lock(store.bucket_mutexes[bucket]);
  if (auto item = store.getIfExists(bucket, req->key); item.has_value()) {
    res->value = item.value().value;
    return true;
  }
  return false;
}

bool ConcurrentKvStore::Put(const PutRequest* req, PutResponse*) {
  // TODO (Part A, Step 3 and Step 4): Implement!

  auto bucket = store.bucket(req->key);

  {
    std::unique_lock lock(store.bucket_mutexes[bucket]);
    store.insertItem(bucket, req->key, req->value);
  }
  
  return true;
  // return true;
}

bool ConcurrentKvStore::Append(const AppendRequest* req, AppendResponse*) {
  // TODO (Part A, Step 3 and Step 4): Implement!

  auto bucket = store.bucket(req->key);
  std::unique_lock lock(store.bucket_mutexes[bucket]);  

  if (auto item = store.getIfExists(bucket, req->key); item.has_value()) {
    store.insertItem(bucket, req->key, item.value().value + req->value);
  } else {
    store.insertItem(bucket, req->key, req->value);
  }
  return true;
}

bool ConcurrentKvStore::Delete(const DeleteRequest* req, DeleteResponse* res) {
  // TODO (Part A, Step 3 and Step 4): Implement!

  auto bucket = store.bucket(req->key);
  std::unique_lock lock(store.bucket_mutexes[bucket]);

  if (auto item = store.getIfExists(bucket, req->key); item.has_value()) {
    res->value = item.value().value;
    store.removeItem(bucket, req->key);
    return true;
  }

  return false;
}

bool ConcurrentKvStore::MultiGet(const MultiGetRequest* req,
                                 MultiGetResponse* res) {
  // TODO (Part A, Step 3 and Step 4): Implement!

  std::vector<std::string> values;
  std::vector<size_t> buckets; // To hold locks for all buckets accessed
  std::vector<std::shared_lock<std::shared_mutex>> locks;


  for (const auto& key : req->keys) {
    
    size_t b = store.bucket(key);

    if (auto item = store.getIfExists(b, key); item.has_value()) {
      buckets.push_back(b); // Acquire lock for the bucket
    } else {
      return false;
    }

  }

  std::sort(buckets.begin(), buckets.end());

  buckets.erase(std::unique(buckets.begin(), buckets.end()), buckets.end());

  for (size_t b : buckets) {
    locks.emplace_back(store.bucket_mutexes[b]);
  }

  for (const auto& key : req->keys) {
    size_t b = store.bucket(key);

    auto item = store.getIfExists(b, key);

    values.push_back(item->value);
  }

  res->values = std::move(values);
  return true;
}

bool ConcurrentKvStore::MultiPut(const MultiPutRequest* req,
                                 MultiPutResponse*) {
  // TODO (Part A, Step 3 and Step 4): Implement!

  std::vector<int> buckets; // To hold locks for all buckets accessed
  std::vector<std::unique_lock<std::shared_mutex>> locks;


  if (req->values.size() != req->keys.size()) {
    return false;
  }

  for (auto key : req->keys) {
    size_t b = store.bucket(key);
    buckets.push_back(b); // Get all the buckets we need    
  }

  std::sort(buckets.begin(), buckets.end());

  buckets.erase(std::unique(buckets.begin(), buckets.end()), buckets.end());

  for (size_t b : buckets) {
    locks.emplace_back(store.bucket_mutexes[b]);
  }

  for (size_t i = 0; i < req->keys.size(); i++) {
    size_t b = store.bucket(req->keys[i]);
    store.insertItem(b, req->keys[i], req->values[i]);
  }






  // if (req->values.size() != req->keys.size()) {
  //   return false;
  // }

  // for (size_t i = 0; i < req->keys.size(); i++) {
  //   const auto& key = req->keys[i];
  //   const auto& value = req->values[i];
  //   bool found = false;
  //   for (size_t b = 0; b < DbMap::BUCKET_COUNT; b++) {
  //     if (store.getIfExists(b, key).has_value()) { // To think about this condition
  //       store.insertItem(b, key, value);
  //       found = true;
  //       break;
  //     }
  //   }
  //   if (!found) {
  //     for (size_t b = 0; b < DbMap::BUCKET_COUNT; b++) {
  //       if (store.buckets[b].size() < 1000) { // To think about this condition
  //         store.insertItem(b, key, value);
  //         found = true;
  //         break;
  //       }
  //     }
  //     if (!found) {
  //       return false;
  //     }
  //   }
  // }
  return true;
}

std::vector<std::string> ConcurrentKvStore::AllKeys() {
  // TODO (Part A, Step 3 and Step 4): Implement!

  std::vector<std::string> keys;
  std::vector<std::unique_lock<std::shared_mutex>> locks;

  for (size_t b = 0; b < DbMap::BUCKET_COUNT; b++) {
    locks.emplace_back(store.bucket_mutexes[b]);
  }

  for (size_t b = 0; b < DbMap::BUCKET_COUNT; b++) {
    for (const auto& item : store.buckets[b]) {
      keys.push_back(item.key);
    }
  }
  return keys;
}
