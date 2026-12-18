#include "metrics.hpp"
#include <iostream>
#include <algorithm>
#include <numeric>
#include <ranges>

std::mutex Metrics::mutex_;
std::map<std::string, int> Metrics::request_counts_;
std::map<std::string, std::vector<double>> Metrics::latencies_;
std::map<std::string, std::pair<int, int>> Metrics::token_counts_;
std::map<std::string, ModelMetrics> Metrics::model_metrics_;

// Static atomic member definitions
std::atomic<long long> Metrics::prompt_tokens_cached_total_{0};
std::atomic<long long> Metrics::prompt_seconds_total_{0};
std::atomic<long long> Metrics::tokens_predicted_total_{0};
std::atomic<long long> Metrics::tokens_predicted_seconds_total_{0};
std::atomic<long long> Metrics::n_decode_total_{0};
std::atomic<long long> Metrics::n_tokens_max_{0};
std::atomic<long long> Metrics::spec_decode_num_draft_tokens_total_{0};
std::atomic<long long> Metrics::spec_decode_num_accepted_tokens_total_{0};
std::atomic<long long> Metrics::spec_decode_num_drafts_total_{0};
std::atomic<double> Metrics::prompt_tokens_seconds_{0.0};
std::atomic<double> Metrics::predicted_tokens_seconds_{0.0};
std::atomic<int> Metrics::requests_processing_{0};
std::atomic<int> Metrics::requests_deferred_{0};
std::atomic<double> Metrics::n_busy_slots_per_decode_{0.0};
std::unordered_map<std::string, std::unique_ptr<Metrics>> Metrics::endpoint_metrics_;

void Metrics::record_request(const std::string& service, const std::string& method) {
    std::lock_guard<std::mutex> lock(mutex_);
    request_counts_[service]++;
    
    std::cout << "[METRICS] Request to " << service << " (" << method << ")" << std::endl;
}

void Metrics::record_latency(const std::string& service, double ms) {
    std::lock_guard<std::mutex> lock(mutex_);
    latencies_[service].push_back(ms);
    
    std::cout << "[METRICS] Latency for " << service << ": " << ms << "ms" << std::endl;
}

void Metrics::record_tokens(const std::string& service, int input_tokens, int output_tokens) {
    std::lock_guard<std::mutex> lock(mutex_);
    token_counts_[service] = {input_tokens, output_tokens};
    
    std::cout << "[METRICS] Tokens for " << service << ": in=" << input_tokens 
              << ", out=" << output_tokens << std::endl;
}

void Metrics::record_model_loaded(const std::string& model_name) {
    std::lock_guard<std::mutex> lock(mutex_);
    model_metrics_[model_name].loaded = true;
    std::cout << "[METRICS] Model loaded: " << model_name << std::endl;
}

void Metrics::record_model_unloaded(const std::string& model_name) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (model_metrics_.contains(model_name)) {
        model_metrics_[model_name].loaded = false;
    }
    std::cout << "[METRICS] Model unloaded: " << model_name << std::endl;
}

std::map<std::string, int> Metrics::get_request_counts() {
    std::lock_guard<std::mutex> lock(mutex_);
    return request_counts_;
}

std::map<std::string, double> Metrics::get_avg_latency() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::map<std::string, double> avg;
    
    for (const auto& [service, latencies] : latencies_) {
        if (!latencies.empty()) {
            avg[service] = std::accumulate(latencies.begin(), latencies.end(), 0.0)
                           / static_cast<double>(latencies.size());
        }
    }

    return avg;
}

std::map<std::string, ModelMetrics> Metrics::get_model_metrics() {
    std::lock_guard<std::mutex> lock(mutex_);
    return model_metrics_;
}

ModelMetrics Metrics::get_model_metrics(const std::string& model_name) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (model_metrics_.contains(model_name)) {
        return model_metrics_.at(model_name);
    }
    return {};
}

std::vector<std::string> Metrics::get_all_model_names() {
    std::lock_guard<std::mutex> lock(mutex_);
    return model_metrics_
           | std::views::keys
           | std::ranges::to<std::vector<std::string>>();
}

void Metrics::record_prompt_tokens_cached(const std::string& service, long long cached) {
    prompt_tokens_cached_total_.fetch_add(cached, std::memory_order_relaxed);
}

void Metrics::record_prompt_seconds(const std::string& service, double seconds) {
    prompt_seconds_total_.fetch_add(static_cast<long long>(seconds * 1000), std::memory_order_relaxed);
}

void Metrics::record_tokens_predicted(const std::string& service, long long predicted) {
    tokens_predicted_total_.fetch_add(predicted, std::memory_order_relaxed);
}

void Metrics::record_tokens_predicted_seconds(const std::string& service, double seconds) {
    tokens_predicted_seconds_total_.fetch_add(static_cast<long long>(seconds * 1000), std::memory_order_relaxed);
}

void Metrics::record_n_decode(const std::string& service) {
    n_decode_total_.fetch_add(1, std::memory_order_relaxed);
}

void Metrics::record_n_tokens_max(const std::string& service, long long max) {
    // Update the maximum value atomically
    long long current = n_tokens_max_.load(std::memory_order_relaxed);
    while (max > current && !n_tokens_max_.compare_exchange_weak(current, max, std::memory_order_relaxed)) {
        // current updated by compare_exchange_weak
    }
}

void Metrics::record_spec_decode_draft_tokens(const std::string& service, long long drafts) {
    spec_decode_num_draft_tokens_total_.fetch_add(drafts, std::memory_order_relaxed);
}

void Metrics::record_spec_decode_accepted_tokens(const std::string& service, long long accepted) {
    spec_decode_num_accepted_tokens_total_.fetch_add(accepted, std::memory_order_relaxed);
}

void Metrics::record_spec_decode_drafts(const std::string& service, long long drafts) {
    spec_decode_num_drafts_total_.fetch_add(drafts, std::memory_order_relaxed);
}

void Metrics::record_requests_processing(const std::string& service, int count) {
    requests_processing_.store(count, std::memory_order_relaxed);
}

void Metrics::record_requests_deferred(const std::string& service, int deferred) {
    requests_deferred_.store(deferred, std::memory_order_relaxed);
}

void Metrics::record_n_busy_slots_per_decode(const std::string& service, double busy) {
    n_busy_slots_per_decode_.store(busy, std::memory_order_relaxed);
}

long long Metrics::get_prompt_tokens_cached_total() {
    return prompt_tokens_cached_total_.load(std::memory_order_relaxed);
}

long long Metrics::get_prompt_seconds_total() {
    return prompt_seconds_total_.load(std::memory_order_relaxed);
}

long long Metrics::get_tokens_predicted_total() {
    return tokens_predicted_total_.load(std::memory_order_relaxed);
}

long long Metrics::get_tokens_predicted_seconds_total() {
    return tokens_predicted_seconds_total_.load(std::memory_order_relaxed);
}

long long Metrics::get_n_decode_total() {
    return n_decode_total_.load(std::memory_order_relaxed);
}

long long Metrics::get_n_tokens_max() {
    return n_tokens_max_.load(std::memory_order_relaxed);
}

long long Metrics::get_spec_decode_draft_tokens_total() {
    return spec_decode_num_draft_tokens_total_.load(std::memory_order_relaxed);
}

long long Metrics::get_spec_decode_accepted_tokens_total() {
    return spec_decode_num_accepted_tokens_total_.load(std::memory_order_relaxed);
}

long long Metrics::get_spec_decode_drafts_total() {
    return spec_decode_num_drafts_total_.load(std::memory_order_relaxed);
}

double Metrics::get_prompt_tokens_seconds() {
    return prompt_tokens_seconds_.load(std::memory_order_relaxed);
}

double Metrics::get_predicted_tokens_seconds() {
    return predicted_tokens_seconds_.load(std::memory_order_relaxed);
}

int Metrics::get_requests_processing() {
    return requests_processing_.load(std::memory_order_relaxed);
}

int Metrics::get_requests_deferred() {
    return requests_deferred_.load(std::memory_order_relaxed);
}

double Metrics::get_n_busy_slots_per_decode() {
    return n_busy_slots_per_decode_.load(std::memory_order_relaxed);
}
