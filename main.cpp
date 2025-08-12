#include <iostream>
#include <memory>

#include "depthai/depthai.hpp"


/**
 * @brief Example to demonstrate strange output from getSrcCrop().
 * @details When trying to confirm desired crop is being effectively applied, I'm using the
 * transformation member of the ImgFrame. Inside of ImgFrame::transformation I get the 'crops'
 * applied via getSrcCrops() which returns a vector of crops. Given the pipeline below, this
 * doesn't make sense to me.This simple app demonstrates this problem/confusion. To use the app:
 * @details 1. Plug in a Luxonis device with a sensor on Socket CAM_A.
 * @details 2. Run 'luxonis_crop_data'.
 * @details 3. Use 'Up-Arrow' and 'Down-Arrow' to 'zoom' in and out.
 * @details 4. Press 'q' to quit.
 * @attention This example was run assuming an Oak-D S2 Camera (which I believe is running RVC2).
 *
 */
int main() {
  // Connect to Camera
  auto device = std::make_shared<dai::Device>(dai::UsbSpeed::SUPER_PLUS);
  auto pipeline = std::make_shared<dai::Pipeline>(device);

  // Create Camera Node
  auto cam_node = pipeline->create<dai::node::Camera>()->build(dai::CameraBoardSocket::CAM_A);
  dai::Node::Output* cam_node_output = nullptr;
  cam_node_output = cam_node->requestFullResolutionOutput( std::nullopt, 30);

  // Create Image Manip Node
  auto manip_node = pipeline->create<dai::node::ImageManip>()->build();

  // Link Camera Output to Manip Input
  cam_node_output->link(manip_node->inputImage);

  // Initialize Image Manip Node
  manip_node->initialConfig->setOutputSize(
      1280, 720 ,dai::ImageManipConfig::ResizeMode::CENTER_CROP);
  manip_node->initialConfig->setFrameType(dai::ImgFrame::Type::NV12);
  manip_node->setMaxOutputFrameSize(1280*720*3);

  // Create input queue to Allow dynamic manipulation of manip config
  auto image_manip_queue = manip_node->inputConfig.createInputQueue();

  // Create output queue to grab images from
  auto img_queue = manip_node->out.createOutputQueue();

  // Start pipeline
  pipeline->start();

  // prep window
  std::string rgb_window("rgb");
  cv::namedWindow(rgb_window);
  auto first_image = img_queue->get<dai::ImgFrame>();
  float current_zoom = 1;
  uint32_t max_width = first_image->transformation.getSourceSize().first;
  uint32_t max_height = first_image->transformation.getSourceSize().second;
  std::cout << "(" << max_width << ", " << max_height << ")" << std::endl;
  auto Zoom = [](double zoom, uint32_t length) -> uint32_t {
    return static_cast<uint32_t>(length/zoom);
  };
  auto CalcLatency = [](const std::chrono::steady_clock::time_point& capture_time) {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now() - capture_time).count();
  };
  std::string crop_msg;
  auto width = Zoom(current_zoom, max_width);
  auto height = Zoom(current_zoom, max_height);
  uint32_t x_crop = static_cast<uint32_t>( (max_width - width)/2 );
  uint32_t y_crop = static_cast<uint32_t>( (max_height - height)/2 );
  while(true) {
    auto img = img_queue->get<dai::ImgFrame>();
    if( auto key_press = cv::waitKey(1); key_press != -1) {
      if(key_press == 'q') {break;}
      if(key_press == 82 || key_press == 84){
        if(key_press == 82){
          current_zoom += 0.1;
        }
        else {
          current_zoom -= 0.1;
        }
        if(current_zoom < 1) { current_zoom = 1; }
        if(current_zoom > 5) {current_zoom = 5; }
        width = Zoom(current_zoom, max_width);
        height = Zoom(current_zoom, max_height);
        x_crop = static_cast<uint32_t>( (max_width - width)/2 );
        y_crop = static_cast<uint32_t>( (max_height - height)/2 );

        // Docs Say that we have to reconfig everything not just what we want to change.
        // Order matters
        auto cfg = std::make_shared<dai::ImageManipConfig>();
        cfg->setFrameType(dai::ImgFrame::Type::NV12);  //type
        cfg->addCrop(x_crop, y_crop, width, height);  // crop
        cfg->setOutputSize(1280, 720,dai::ImageManipConfig::ResizeMode::CENTER_CROP);
        image_manip_queue->send(cfg);
      }
    }
    auto img_mat = img->getCvFrame();
    auto crops = img->transformation.getSrcCrops();
    int x = 50, y = 50;
    crop_msg = "(width, height, x_crop, y_crop, latency(ms)): ("
        + std::to_string(width)
        + ", " + std::to_string( height)
        + ", " + std::to_string(x_crop)
        + ", " + std::to_string(y_crop)
        + ", " + std::to_string(CalcLatency(img->getTimestamp())) +  ")";
    cv::putText(
        img_mat, crop_msg, cv::Point(x, y-15), cv::FONT_HERSHEY_PLAIN, 1, cv::Scalar(0,0,0));
    int idx = 0;
    for(const auto& crop : crops){
      std::string title  = "Crop " + std::to_string(idx++);
      std::string w = "crop.size.width:  " + std::to_string(crop.size.width);
      std::string h = "crop.size.height: " + std::to_string(crop.size.height);
      std::string x0     = "x0:          " + std::to_string(crop.getPoints().begin()->x);
      std::string y0     = "y0:          " + std::to_string(crop.getPoints().begin()->y);

      cv::putText(img_mat, title, cv::Point(x,y), cv::FONT_HERSHEY_PLAIN, 1, cv::Scalar(0,0,0));
      cv::putText(img_mat, w, cv::Point(x,y+20), cv::FONT_HERSHEY_PLAIN, 1, cv::Scalar(0,0,0));
      cv::putText(img_mat, h, cv::Point(x,y+35), cv::FONT_HERSHEY_PLAIN, 1, cv::Scalar(0,0,0));
      cv::putText(img_mat, x0, cv::Point(x,y+50), cv::FONT_HERSHEY_PLAIN, 1, cv::Scalar(0,0,0));
      cv::putText(img_mat, y0, cv::Point(x,y+65), cv::FONT_HERSHEY_PLAIN, 1, cv::Scalar(0,0,0));
      y+=100;
    }

    cv::imshow(rgb_window, img_mat);

  }

  pipeline->stop();
  device->close();
  cv::destroyAllWindows();

  return 0;
}
