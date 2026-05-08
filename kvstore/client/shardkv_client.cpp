#include "shardkv_client.hpp"

std::optional<std::string> ShardKvClient::Get(const std::string& key) {
  // Query shardcontroller for config
  auto config = this->Query();
  if (!config) return std::nullopt;

  // find responsible server in config
  std::optional<std::string> server = config->get_server(key);
  if (!server) return std::nullopt;

  return SimpleClient{*server}.Get(key);
}

bool ShardKvClient::Put(const std::string& key, const std::string& value) {
  // Query shardcontroller for config
  auto config = this->Query();
  if (!config) return false;

  // find responsible server in config, then make Put request
  std::optional<std::string> server = config->get_server(key);
  if (!server) return false;
  return SimpleClient{*server}.Put(key, value);
}

bool ShardKvClient::Append(const std::string& key, const std::string& value) {
  // Query shardcontroller for config
  auto config = this->Query();
  if (!config) return false;

  // find responsible server in config, then make Append request
  std::optional<std::string> server = config->get_server(key);
  if (!server) return false;
  return SimpleClient{*server}.Append(key, value);
}

std::optional<std::string> ShardKvClient::Delete(const std::string& key) {
  // Query shardcontroller for config
  auto config = this->Query();
  if (!config) return std::nullopt;

  // find responsible server in config, then make Delete request
  std::optional<std::string> server = config->get_server(key);
  if (!server) return std::nullopt;
  return SimpleClient{*server}.Delete(key);
}

std::optional<std::vector<std::string>> ShardKvClient::MultiGet(
    const std::vector<std::string>& keys) {
  std::vector<std::string> values(keys.size()); // pre-size, not just reserve

  auto config = this->Query();
  if (!config) return std::nullopt;

  // server_to_keys maps server --> vector of (original_index, key) pairs
  std::map<std::string, std::vector<std::pair<size_t, std::string>>> server_to_keys;

  for (size_t i = 0; i < keys.size(); ++i) {
    std::optional<std::string> server = config->get_server(keys[i]);
    if (!server) return std::nullopt;
    server_to_keys[*server].emplace_back(i, keys[i]);
  }

  for (const auto& [server, indexed_keys] : server_to_keys) {
    // Extract just the keys to send
    std::vector<std::string> keys_for_server;
    keys_for_server.reserve(indexed_keys.size());
    for (const auto& [idx, key] : indexed_keys) {
      keys_for_server.push_back(key);
    }

    auto res = SimpleClient{server}.MultiGet(keys_for_server);
    if (!res) return std::nullopt;

    // Place results back at their original indices
    for (size_t j = 0; j < indexed_keys.size(); ++j) {
      values[indexed_keys[j].first] = (*res)[j];
    }
  }

  return values;
}

bool ShardKvClient::MultiPut(const std::vector<std::string>& keys,
                             const std::vector<std::string>& values) {
  // TODO (Part B, Step 3): Implement!

  if (keys.size() != values.size()) return false;

  auto config = this->Query();
  if (!config) return false;

  // server_to_keys maps server --> [<vector of keys to send to server>, <vector of values to send to server>]
  std::map<std::string, std::array<std::vector<std::string>, 2>> server_to_keys;

  for (size_t i = 0; i < keys.size(); i++) {
    std::optional<std::string> server = config->get_server(keys[i]);
    if (!server) return false;
    server_to_keys[*server][0].push_back(keys[i]);
    server_to_keys[*server][1].push_back(values[i]);
  }

  for (const auto& [server, keys_and_values] : server_to_keys) {
    auto res = SimpleClient{server}.MultiPut(keys_and_values[0], keys_and_values[1]);
    if (!res) return false;
  }


  return true;
}

// Shardcontroller functions
std::optional<ShardControllerConfig> ShardKvClient::Query() {
  QueryRequest req;
  if (!this->shardcontroller_conn->send_request(req)) return std::nullopt;

  std::optional<Response> res = this->shardcontroller_conn->recv_response();
  if (!res) return std::nullopt;
  if (auto* query_res = std::get_if<QueryResponse>(&*res)) {
    return query_res->config;
  }

  return std::nullopt;
}

bool ShardKvClient::Move(const std::string& dest_server,
                         const std::vector<Shard>& shards) {
  MoveRequest req{dest_server, shards};
  if (!this->shardcontroller_conn->send_request(req)) return false;

  std::optional<Response> res = this->shardcontroller_conn->recv_response();
  if (!res) return false;
  if (auto* move_res = std::get_if<MoveResponse>(&*res)) {
    return true;
  }

  return false;
}
