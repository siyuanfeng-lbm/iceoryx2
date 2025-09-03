#include "iox2/node.hpp"
#include "iox/vector.hpp"
#include "iox2/publisher.hpp"
#include "iox2/service_name.hpp"
#include "message.pb.h"
#include <iostream>
#include <thread>
#include <chrono>
#include "google/protobuf/timestamp.pb.h"
#include "google/protobuf/util/time_util.h"

#include "iox2/log.hpp"
const auto SERVICE_NAME = iox2::ServiceName::create("sensor_data_service").expect("valid service name");
const size_t MAX_MESSAGE_SIZE = 1024; // Adjust based on your protobuf message size
constexpr iox::units::Duration CYCLE_TIME = iox::units::Duration::fromMilliseconds(1);

struct TestData {
    iox::vector<uint8_t, MAX_MESSAGE_SIZE> data; // NOLINT
};

int main() {
    using namespace iox2;
    // Initialize the iceoryx2 node
    set_log_level_from_env_or(LogLevel::Info);
    auto node = iox2::NodeBuilder().create<iox2::ServiceType::Ipc>().expect("successful node creation");

    // Create service
    auto service = node.service_builder(SERVICE_NAME)
        .publish_subscribe<TestData>()
        .open_or_create()
        .expect("successful service creation/opening");

    // Create publisher
    auto publisher = service.publisher_builder().create().expect("successful publisher creation");

    std::cout << "Publisher started. Press Ctrl+C to stop." << std::endl;

    int counter = 0;

    while (node.wait(CYCLE_TIME).has_value()) {
        // Create and populate protobuf message
        example::SensorData sensor_data;
        sensor_data.set_sensor_id("temp_sensor_01");
        sensor_data.set_temperature(20.5 + (counter % 10));
        sensor_data.set_humidity(45.2 + (counter % 5));
        google::protobuf::Timestamp* timestamp = sensor_data.mutable_send_timestamp();
        // *timestamp = google::protobuf::util::TimeUtil::GetCurrentTime();

        auto now = std::chrono::system_clock::now();
        // Cast the time point to nanoseconds duration since the epoch
        auto nanoseconds_since_epoch = std::chrono::duration_cast<std::chrono::nanoseconds>(
            now.time_since_epoch()
        );
        // Extract the total count of nanoseconds
        long long total_nanoseconds = nanoseconds_since_epoch.count();

        // Calculate seconds and remaining nanoseconds
        *timestamp = google::protobuf::util::TimeUtil::NanosecondsToTimestamp(total_nanoseconds);

        // Add some example values
        for (int i = 0; i < 3; ++i) {
            sensor_data.add_values(counter * 10 + i);
        }

        // Serialize protobuf message
        std::string serialized_data;
        if (!sensor_data.SerializeToString(&serialized_data)) {
            std::cerr << "Failed to serialize protobuf message" << std::endl;
            continue;
        }
        if (serialized_data.size() > MAX_MESSAGE_SIZE) {
            std::cerr << "Serialized message too large: " << serialized_data.size() << std::endl;
            continue;
        }

        TestData stuff;
        stuff.data.resize(serialized_data.size());
        // Copy serialized data to iceoryx2 sample
        std::memcpy(stuff.data.data(), serialized_data.data(), serialized_data.size());

        // Get sample from iceoryx2 and copy serialized data
        auto sample = publisher.loan_uninit().expect("acquire sample");
        auto initialized_sample = sample.write_payload(stuff);

        // Send the sample
        auto send_result = iox2::send(std::move(initialized_sample)).expect("send successful");

        std::cout << "Send sample " << counter << "..." << timestamp->seconds() << ", " << timestamp->nanos() << ", size:" << stuff.data.size() << std::endl;
        ++counter;
    }

    return 0;
}
