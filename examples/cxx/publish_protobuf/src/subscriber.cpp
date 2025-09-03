// Copyright (c) 2024 Contributors to the Eclipse Foundation
//
// See the NOTICE file(s) distributed with this work for additional
// information regarding copyright ownership.
//
// This program and the accompanying materials are made available under the
// terms of the Apache Software License 2.0 which is available at
// https://www.apache.org/licenses/LICENSE-2.0, or the MIT license
// which is available at https://opensource.org/licenses/MIT.
//
// SPDX-License-Identifier: Apache-2.0 OR MIT

#include <iostream>

#include "iox/duration.hpp"
#include "iox2/log.hpp"
#include "message.pb.h"
#include "iox2/node.hpp"
#include "iox2/service_name.hpp"
#include "iox2/service_type.hpp"
#include "google/protobuf/timestamp.pb.h"
#include "google/protobuf/util/time_util.h"

constexpr iox::units::Duration CYCLE_TIME = iox::units::Duration::fromMilliseconds(0);
const auto SERVICE_NAME = iox2::ServiceName::create("sensor_data_service").expect("valid service name");
const size_t MAX_MESSAGE_SIZE = 1024; // Adjust based on your protobuf message size

struct TestData {
    iox::vector<uint8_t, MAX_MESSAGE_SIZE> data; // NOLINT
};

auto main() -> int {
    using namespace iox2;
    set_log_level_from_env_or(LogLevel::Info);
    auto node = NodeBuilder().create<ServiceType::Ipc>().expect("successful node creation");

    auto service = node.service_builder(SERVICE_NAME)
                       .publish_subscribe<TestData>()
                       .open_or_create()
                       .expect("successful service creation/opening");

    auto subscriber = service.subscriber_builder().create().expect("successful subscriber creation");

    std::cout << "Subscriber ready to receive data!" << std::endl;

    while (node.wait(CYCLE_TIME).has_value()) {
        auto sample = subscriber.receive().expect("receive succeeds");

        while (sample.has_value()) {
          example::SensorData sensor_data;
          if (sensor_data.ParseFromArray(sample->payload().data.data(), sample->payload().data.size())) {
              auto time_sent = sensor_data.send_timestamp();

              // std::this_thread::sleep_for(std::chrono::milliseconds(50));
              auto now = std::chrono::system_clock::now();
              // Cast the time point to nanoseconds duration since the epoch
              auto nanoseconds_since_epoch = std::chrono::duration_cast<std::chrono::nanoseconds>(
                  now.time_since_epoch()
              );
              // Extract the total count of nanoseconds
              int64_t ns_now = nanoseconds_since_epoch.count();
              int64_t ns_sent = google::protobuf::util::TimeUtil::TimestampToNanoseconds(time_sent);
              int64_t diff = ns_now - ns_sent;

              std::cout << "Received: sensor_id=" << sensor_data.sensor_id()
                        //<< ", temperature=" << sensor_data.temperature()
                        //<< ", humidity=" << sensor_data.humidity()
                        << ", temperature=" << ns_now
                        << ", humidity=" << ns_sent
                        << ", time diff=" << diff / 1e6 << std::endl;
          } else {
              std::cerr << "Failed to parse protobuf message" << std::endl;
          }

          sample = subscriber.receive().expect("receive succeeds");
        }
    }

    std::cout << "exit" << std::endl;

    return 0;
}
