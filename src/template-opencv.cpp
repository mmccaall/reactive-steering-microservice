/*
 * Copyright (C) 2020  Christian Berger
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

// FOR CSV log
#include <fstream>
#include <iomanip>
#include <ctime>

// Include the single-file, header-only middleware libcluon to create high-performance microservices
#include "cluon-complete.hpp"
// Include the OpenDLV Standard Message Set that contains messages that are usually exchanged for automotive or robotic applications 
#include "opendlv-standard-message-set.hpp"

// Include the GUI and image processing header files from OpenCV
#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>

int32_t main(int32_t argc, char **argv) {
    int32_t retCode{1};
    // Parse the command line parameters as we require the user to specify some mandatory information on startup.
    auto commandlineArguments = cluon::getCommandlineArguments(argc, argv);
    if ( (0 == commandlineArguments.count("cid")) ||
         (0 == commandlineArguments.count("name")) ||
         (0 == commandlineArguments.count("width")) ||
         (0 == commandlineArguments.count("height")) ) {
        std::cerr << argv[0] << " attaches to a shared memory area containing an ARGB image." << std::endl;
        std::cerr << "Usage:   " << argv[0] << " --cid=<OD4 session> --name=<name of shared memory area> [--verbose]" << std::endl;
        std::cerr << "         --cid:    CID of the OD4Session to send and receive messages" << std::endl;
        std::cerr << "         --name:   name of the shared memory area to attach" << std::endl;
        std::cerr << "         --width:  width of the frame" << std::endl;
        std::cerr << "         --height: height of the frame" << std::endl;
        std::cerr << "Example: " << argv[0] << " --cid=253 --name=img --width=640 --height=480 --verbose" << std::endl;
    }
    else {
        // Extract the values from the command line parameters
        const std::string NAME{commandlineArguments["name"]};
        const uint32_t WIDTH{static_cast<uint32_t>(std::stoi(commandlineArguments["width"]))};
        const uint32_t HEIGHT{static_cast<uint32_t>(std::stoi(commandlineArguments["height"]))};
        const bool VERBOSE{commandlineArguments.count("verbose") != 0};
        const bool LOG_CSV{commandlineArguments.count("csv") != 0};

        // Attach to the shared memory.
        std::unique_ptr<cluon::SharedMemory> sharedMemory{new cluon::SharedMemory{NAME}};
        if (sharedMemory && sharedMemory->valid()) {
            std::clog << argv[0] << ": Attached to shared memory '" << sharedMemory->name() << " (" << sharedMemory->size() << " bytes)." << std::endl;

            // Interface to a running OpenDaVINCI session where network messages are exchanged.
            // The instance od4 allows you to send and receive messages.
            cluon::OD4Session od4{static_cast<uint16_t>(std::stoi(commandlineArguments["cid"]))};

            opendlv::proxy::GroundSteeringRequest gsr;
            std::mutex gsrMutex;
            auto onGroundSteeringRequest = [&gsr, &gsrMutex](cluon::data::Envelope &&env){
                // The envelope data structure provide further details, such as sampleTimePoint as shown in this test case:
                // https://github.com/chrberger/libcluon/blob/master/libcluon/testsuites/TestEnvelopeConverter.cpp#L31-L40
                std::lock_guard<std::mutex> lck(gsrMutex);
                gsr = cluon::extractMessage<opendlv::proxy::GroundSteeringRequest>(std::move(env));
                // std::cout << "lambda: groundSteering = " << gsr.groundSteering() << std::endl; // Original groundSteering from recording
            };

            od4.dataTrigger(opendlv::proxy::GroundSteeringRequest::ID(), onGroundSteeringRequest);

            // ==== READ IR SENSORS ====
            // Variables to store IR sensor values
            double leftIR = 0.005;   // Default baseline (no object)
            double rightIR = 0.005;
            std::mutex irMutex;

            // Subscriber for IR sensors (VoltageReading with senderStamp=1)
            // Single callback for ALL IR sensors (both left and right)
            auto onIRReading = [&leftIR, &rightIR, &irMutex](cluon::data::Envelope &&env) {
                std::lock_guard<std::mutex> lck(irMutex);
                auto msg = cluon::extractMessage<opendlv::proxy::VoltageReading>(std::move(env));
                
                if (env.senderStamp() == 1) {
                    leftIR = msg.voltage();
                    // std::cout << "Left IR: " << msg.voltage() << std::endl;
                } 
                else if (env.senderStamp() == 3) {
                    rightIR = msg.voltage();
                    // std::cout << "Right IR: " << msg.voltage() << std::endl;
                }
                else {
                    // maybe log unknown sender stamps (like 99)
                }
            };
            od4.dataTrigger(opendlv::proxy::VoltageReading::ID(), onIRReading);

            // ==== READ US DISTANCE SENSOR (FRONT) ====
            double frontDistance = 5.0;  // default far
            std::mutex distanceMutex;

            auto onDistanceReading = [&frontDistance, &distanceMutex](cluon::data::Envelope &&env) {
                std::lock_guard<std::mutex> lck(distanceMutex);
                auto msg = cluon::extractMessage<opendlv::proxy::DistanceReading>(std::move(env));
                if (env.senderStamp() == 0) {  // Front sensor
                    frontDistance = msg.distance();
                }
            };
            od4.dataTrigger(opendlv::proxy::DistanceReading::ID(), onDistanceReading);

            // ==== READ GYROSCOPE (ANGULAR VELOCITY Z) ====
            double angularVelocityZ = 0.0;  // rad/s
            std::mutex angularMutex;

            auto onAngularVelocity = [&angularVelocityZ, &angularMutex](cluon::data::Envelope &&env) {
                std::lock_guard<std::mutex> lck(angularMutex);
                auto msg = cluon::extractMessage<opendlv::proxy::AngularVelocityReading>(std::move(env));
                if (env.senderStamp() == 0) {  // Main gyroscope
                    angularVelocityZ = msg.angularVelocityZ();
                }
            };
            od4.dataTrigger(opendlv::proxy::AngularVelocityReading::ID(), onAngularVelocity);

            // ==== CSV LOGGING SETUP ====
            std::ofstream steeringLog;
            if(LOG_CSV) {
                steeringLog.open("/output/steering_output.csv", std::ios::out | std::ios::trunc); // In Docker it needs mounted memory
                if (steeringLog.is_open()) {
                    steeringLog << "timestamp_seconds;timestamp_microseconds;groundSteering\n";
                    std::clog << "Steering log opened: steering_output.csv" << std::endl;
                } else {
                    std::cerr << "Warning: Could not open steering_output.csv for writing" << std::endl;
                }
            }
 
            // Endless loop; end the program by pressing Ctrl-C.
            while (od4.isRunning()) {
                // OpenCV data structure to hold an image.
                cv::Mat img;

                // Wait for a notification of a new frame.
                sharedMemory->wait();

                // Lock the shared memory.
                sharedMemory->lock();
                {
                    // Copy the pixels from the shared memory into our own data structure.
                    cv::Mat wrapped(HEIGHT, WIDTH, CV_8UC4, sharedMemory->data());
                    img = wrapped.clone();
                }

                // ==== READ TIMESTAMP ====
                auto timestampPair = sharedMemory->getTimeStamp();
                cluon::data::TimeStamp sampleTimeStamp = timestampPair.second;

                // (here, you can add some code to check the sampleTimePoint when the current frame was captured)
                sharedMemory->unlock();

                // ==== READ SENSORS WITH MUTEX ====
                double currentLeftIR, currentRightIR, currentfrontDistance, currentAngularVelocityZ;
                {
                    std::lock_guard<std::mutex> lck(irMutex);
                    currentLeftIR = leftIR;
                    currentRightIR = rightIR;
                    currentfrontDistance = frontDistance;
                    currentAngularVelocityZ = angularVelocityZ;
                }

                /*
                //_ _ _ _ _ OBJECT DETECTION (deprecated) _ _ _ _ _

                // ==== HSV COLOR MASKING ====
                // Region of interest:
                // Region 1: 50% to 83% of height (full width)
                int startY1 = static_cast<int>(img.rows * 0.50);
                int endY1 = static_cast<int>(img.rows * 0.83);
                cv::Rect roi1(0, startY1, img.cols, endY1 - startY1);
                cv::Mat region1 = img(roi1);  // Lightweight view

                // Region 2: 83% to 100% of height - IGNORE middle bottom (X: 50-60%)
                int startY2 = static_cast<int>(img.rows * 0.83);
                int endY2 = img.rows;  // 100%
                int height2 = endY2 - startY2;
                
                // Left part: 0% to 50% width
                int startX_Left = 0;
                int endX_Left = static_cast<int>(img.cols * 0.50);
                cv::Rect roi2_Left(startX_Left, startY2, endX_Left - startX_Left, height2);
                cv::Mat region2_Left = img(roi2_Left);
                
                // Right part: 70% to 100% width
                int startX_Right = static_cast<int>(img.cols * 0.70);
                int endX_Right = img.cols;
                cv::Rect roi2_Right(startX_Right, startY2, endX_Right - startX_Right, height2);
                cv::Mat region2_Right = img(roi2_Right);

                // Create a mask to visualize all regions at once
                cv::Mat mask = cv::Mat::zeros(img.size(), CV_8UC1);

                // Fill region 1 (50-85% height, FULL width)
                cv::rectangle(mask, roi1, cv::Scalar(255), cv::FILLED);

                // Fill region 2 LEFT (bottom-left: 0-50% width)
                cv::rectangle(mask, roi2_Left, cv::Scalar(255), cv::FILLED);
                
                // Fill region 2 RIGHT (bottom-right: 60-100% width)
                cv::rectangle(mask, roi2_Right, cv::Scalar(255), cv::FILLED);

                // ==== COLOR FILTERING ====
                // Process ONLY the regions
                cv::Mat yellow_mask = cv::Mat::zeros(img.size(), CV_8UC1);
                cv::Mat blue_mask = cv::Mat::zeros(img.size(), CV_8UC1);
                
                // Define color ranges HSV 
                cv::Scalar blue_lower(85, 100, 30); // 
                cv::Scalar blue_upper(140, 255, 255); // 
                cv::Scalar yellow_lower(10, 0, 125);
                cv::Scalar yellow_upper(35, 255, 255);
                
                // Process region1 (50-85% height, full width)
                cv::Mat hsv1;
                cv::cvtColor(region1, hsv1, cv::COLOR_BGR2HSV);
                cv::Mat yellow1, blue1;
                cv::inRange(hsv1, yellow_lower, yellow_upper, yellow1);
                cv::inRange(hsv1, blue_lower, blue_upper, blue1);
                yellow1.copyTo(yellow_mask(roi1));
                blue1.copyTo(blue_mask(roi1));
                
                // Process region2_Left (bottom-left: 0-50% width)
                cv::Mat hsv2_left;
                cv::cvtColor(region2_Left, hsv2_left, cv::COLOR_BGR2HSV);
                cv::Mat yellow2_left, blue2_left;
                cv::inRange(hsv2_left, yellow_lower, yellow_upper, yellow2_left);
                cv::inRange(hsv2_left, blue_lower, blue_upper, blue2_left);
                yellow2_left.copyTo(yellow_mask(roi2_Left));
                blue2_left.copyTo(blue_mask(roi2_Left));
                
                // Process region2_Right (bottom-right: 60-100% width)
                cv::Mat hsv2_right;
                cv::cvtColor(region2_Right, hsv2_right, cv::COLOR_BGR2HSV);
                cv::Mat yellow2_right, blue2_right;
                cv::inRange(hsv2_right, yellow_lower, yellow_upper, yellow2_right);
                cv::inRange(hsv2_right, blue_lower, blue_upper, blue2_right);
                yellow2_right.copyTo(yellow_mask(roi2_Right));
                blue2_right.copyTo(blue_mask(roi2_Right));
                
                // ==== IDENTIFY OBJECTS ====                
                // Declare the center vectors to hold the centroids of the detected objects
                std::vector<cv::Point> yellow_centers;
                std::vector<cv::Point> blue_centers;
                std::vector<cv::Point> red_centers; // not yet implemented

                // ==== YELLOW CONE DETECTION ====
                // Data structures to hold the contours
                std::vector<std::vector<cv::Point>> yellow_contours;
                std::vector<cv::Vec4i> yellow_hierarchy;

                // Find contours on the yellow mask
                // RETR_EXTERNAL gets only the outer boundaries (ignores holes inside objects)
                // CHAIN_APPROX_SIMPLE compresses horizontal/vertical/diagonal segments to save memory
                cv::findContours(yellow_mask, yellow_contours, yellow_hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
                
                for (size_t i = 0; i < yellow_contours.size(); i++) {
                    // 1. Calculate area to filter out noise
                    double area = cv::contourArea(yellow_contours[i]);
                    // Small blobs are ignored as noise. Larger blobs are real cones.
                    if (area > 250) { // Adjust this threshold based on how far away the cones are
                        
                        // 2. Draw the exact outline of the shape (Yellow color, thickness 2)
                        cv::drawContours(img, yellow_contours, static_cast<int>(i), cv::Scalar(0, 255, 255), 2);

                        // 3. Calculate the center point (Centroid) using Image Moments
                        cv::Moments M = cv::moments(yellow_contours[i]);
                        //m00 is the total area, m10/m00 gives the X centroid, m01/m00 gives Y.
                        if (M.m00 != 0) { // Prevent divide-by-zero
                            int cx = static_cast<int>(M.m10 / M.m00); // cx is the X-coordinate of  object's center! 
                            int cy = static_cast<int>(M.m01 / M.m00);
                            yellow_centers.push_back(cv::Point(cx, cy)); // Push into vector yellow_centers
                            // Draw a small red dot at the center of the object
                            cv::circle(img, cv::Point(cx, cy), 5, cv::Scalar(0, 0, 255), -1);
                        }
                        
                        // Optional: If you still want a box around the shape, you can add this:
                        cv::Rect boundingBox = cv::boundingRect(yellow_contours[i]);
                        cv::rectangle(img, boundingBox, cv::Scalar(0, 200, 255), 1);
                    }
                }

                 // ==== BLUE CONE DETECTION ====
                std::vector<std::vector<cv::Point>> blue_contours;
                std::vector<cv::Vec4i> blue_hierarchy;

                cv::findContours(blue_mask, blue_contours, blue_hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

                for (size_t i = 0; i < blue_contours.size(); i++) {
                    double area = cv::contourArea(blue_contours[i]);

                    if (area > 170) {
                        // Draw outline in blue (BGR: 255, 0, 0)
                        cv::drawContours(img, blue_contours, static_cast<int>(i), cv::Scalar(255, 0, 0), 2);

                        // Compute centroid
                        cv::Moments M = cv::moments(blue_contours[i]);
                        if (M.m00 != 0) {
                            int cx = static_cast<int>(M.m10 / M.m00);
                            int cy = static_cast<int>(M.m01 / M.m00);
                            blue_centers.push_back(cv::Point(cx, cy)); //push into vector blue_centers
                            // Draw a small green dot at the center
                            cv::circle(img, cv::Point(cx, cy), 5, cv::Scalar(0, 255, 0), -1);
                        }

                        // Bounding box
                        cv::Rect boundingBox = cv::boundingRect(blue_contours[i]);
                        cv::rectangle(img, boundingBox, cv::Scalar(255, 100, 0), 1);
                    }
                }

                if (VERBOSE) {
                    // ==== PRINT DETECTED CENTERS ====
                    // std::cout << "Yellow cone centers (" << yellow_centers.size() << " detected):" << std::endl;
                    // for (size_t i = 0; i < yellow_centers.size(); i++) {
                    //     std::cout << "  Yellow[" << i << "]: x=" << yellow_centers[i].x << ", y=" << yellow_centers[i].y << std::endl;
                    // }

                    // std::cout << "Blue cone centers (" << blue_centers.size() << " detected):" << std::endl;
                    // for (size_t i = 0; i < blue_centers.size(); i++) {
                    //     std::cout << "  Blue[" << i << "]: x=" << blue_centers[i].x << ", y=" << blue_centers[i].y << std::endl;
                    // }
                }

                //_ _ _ _ _ END OBJECT DETECTION (deprecated) _ _ _ _ _
                */

                // ==== STEERING ANGLE GENERATION ====
                double finalSteering = 0.0;
                double smoothedSteering = 0.0;

                // Simple threat calculation based of left/right Infrared sensors voltage reading spikes
                double threat = (currentRightIR - currentLeftIR) * 2.0;

                // Front UltraSound distance urgency factor
                double urgencyFactor = 1.0;
                if (currentfrontDistance < 0.5 && currentfrontDistance > 0) {
                    urgencyFactor = 2;  // Boost steering score for when a front obstacle is detected close (< 0.5m)
                }
                threat = threat * urgencyFactor;
                
                // Gyro damping (correction based on angularVelocityZ oscillation)
                double gyroDamping = currentAngularVelocityZ / 800.0;
                
                // Blend
                double rawSteering = threat + gyroDamping;
                                
                // Smoothing factor
                smoothedSteering = rawSteering * 0.5;
                finalSteering = std::max(-0.3, std::min(0.3, smoothedSteering)); 
                // ^^^^
                // STEERING ANGLE 

                // ==== LOG STEERING COMMAND TO CSV ====
                if (steeringLog.is_open()) { // Open write to CSV file
                    steeringLog << sampleTimeStamp.seconds() << ";"
                                << sampleTimeStamp.microseconds() << ";"
                                << std::fixed << std::setprecision(6) << finalSteering << "\n";
                    steeringLog.flush();  // Ensure data is written to csv
                }

                // ==== SEND STEERING COMMAND ====
                opendlv::proxy::GroundSteeringRequest steeringMsg; 
                steeringMsg.groundSteering(finalSteering);
                od4.send(steeringMsg);

                {
                    std::lock_guard<std::mutex> lck(gsrMutex);
                    std::cout << std::fixed << std::setprecision(8) << "group_09;" << sampleTimeStamp.seconds() << sampleTimeStamp.microseconds() << ";" << finalSteering <<std::endl; // for debuging: << " Threat:" << threat << " Veloc:" << gyroDamping
                }

                // Display image on your screen.
                if (VERBOSE) {
                    cv::imshow(sharedMemory->name().c_str(), img); 

                    // // Show the binary masks (white = detected)
                    // cv::imshow("Yellow Mask", yellow_mask);
                    // cv::imshow("Blue Mask", blue_mask);
                    // cv::imshow(sharedMemory->name().c_str(), img); // Displays object detection if object detection enabled
                    cv::waitKey(1);
                }
            }

            // Close csv log
            if (steeringLog.is_open()) {
                steeringLog.close();
                std::clog << "Steering csv log closed. Total entries written." << std::endl;
            }

        }

        retCode = 0;
    }
    return retCode;
}

