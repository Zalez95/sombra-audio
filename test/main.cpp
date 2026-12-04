#include <chrono>
#include <thread>
#include <iomanip>
#include <iostream>
#include <saudio/Context.h>
#include <saudio/AudioEngine.h>
#include <saudio/Sound.h>
#include <saudio/FileDataSource.h>

static std::ostream& putTime(std::ostream& os)
{
	static const char timeFormat[] = "%Y/%m/%d %H:%M:%S";
	using namespace std::chrono;

	system_clock::time_point now = system_clock::now();
	system_clock::duration tp = now.time_since_epoch();
	tp -= duration_cast<seconds>(tp);

	std::time_t tt = system_clock::to_time_t(now);
	return os
		<< std::put_time(std::localtime(&tt), timeFormat)
		<< '.' << std::setw(3) << std::setfill('0') << tp / milliseconds(1);
}


class AudioLogHandler : public saudio::LogHandler
{
public:		// Functions
	virtual void error(const char* str) override
	{ putTime(std::cout) << " [error]\t" << str << std::endl; };
	virtual void warning(const char* str) override
	{ putTime(std::cout) << " [warn]\t" << str << std::endl; };
	virtual void info(const char* str) override
	{ putTime(std::cout) << " [info]\t" << str << std::endl; };
	virtual void debug(const char* str) override
	{ putTime(std::cout) << " [debug]\t" << str << std::endl; };
};


int main()
{
	AudioLogHandler sAudioLogHandler;

	// Create the audio context
	saudio::Context::Config audioContextConfig;
	audioContextConfig.logHandler = &sAudioLogHandler;
	if (!saudio::Context::start(audioContextConfig)) {
		std::cerr << "Failed to start the audio Context" << std::endl;
		return -1;
	}

	std::unique_ptr<saudio::Device> device;
	std::unique_ptr<saudio::AudioEngine> audioEngine;
	std::unique_ptr<saudio::FileDataSource> dataSource;
	std::unique_ptr<saudio::Sound> sound;

	try {
		saudio::Device::Config audioDeviceConfig;
		for (const auto& deviceInfo : saudio::Device::getDeviceInfos()) {
			if (deviceInfo.isDefault) {
				device = std::make_unique<saudio::Device>(deviceInfo, audioDeviceConfig);
				if (!device->good()) {
					throw std::runtime_error("Failed to create the Device");
				}
				break;
			}
		}
		if (!device) {
			throw std::runtime_error("Default device not found");
		}

		// Create the AudioEngine and Sound
		saudio::AudioEngine::Config audioEngineConfig;
		audioEngine = std::make_unique<saudio::AudioEngine>(audioEngineConfig);
		if (!audioEngine->good()) {
			throw std::runtime_error("Failed to Create the AudioEngine");
		}

		dataSource = std::make_unique<saudio::FileDataSource>(*audioEngine, "file_example_MP3_1MG.mp3");
		if (!dataSource->good()) {
			throw std::runtime_error("Failed to Create the FileDataSource");
		}

		sound = std::make_unique<saudio::Sound>(audioEngine.get());
		if (!sound->good()) {
			throw std::runtime_error("Failed to Create the Sound");
		}
		sound->setLooping(false)
			.bind(dataSource.get());

		// Run
		std::cout << "==== START ====" << std::endl;
		device->addDeviceDataListener(audioEngine.get());
		device->start();

		bool stop = false;
		while (!stop) {
			char option;
			std::cout << "Options:\n\t1 -> stop test program\n"
				<< "\t2 -> list devices\n\t3 -> change device\n"
				<< "\t4 -> play\n\t5 -> pause\n\t6 -> stop\n\t7 -> change loop"
				<< std::endl;
			std::cin >> option;

			switch (option) {
				case '1': {
					stop = true;
				} break;
				case '2': {
					saudio::Device::DeviceInfo activeDeviceInfo = {};
					device->getDeviceInfo(activeDeviceInfo);

					std::cout << "Devices:" << std::endl;
					std::size_t index = 0;
					for (const auto& deviceInfo : saudio::Device::getDeviceInfos()) {
						std::cout << "\t" << index++ << ": "
							<< "\"" << deviceInfo.name << "\""
							<< " default=" << deviceInfo.isDefault
							<< " active=" << (activeDeviceInfo.name == deviceInfo.name)
							<< std::endl;
					}
				} break;
				case '3': {
					std::size_t deviceIndex = -1;
					std::cin >> deviceIndex;

					auto infos = saudio::Device::getDeviceInfos();
					if (deviceIndex < infos.size()) {
						auto device2 = std::make_unique<saudio::Device>(infos[deviceIndex], audioDeviceConfig);
						if (!device2->good()) {
							throw std::runtime_error("Failed to set the audio Device");
						}

						device->stop();
						device->removeDeviceDataListener(audioEngine.get());
						device2->addDeviceDataListener(audioEngine.get());
						device2->start();

						device = std::move(device2);
					}
					else {
						std::cerr << "Invalid device" << std::endl;
					}
				} break;
				case '4': {
					sound->play();
				} break;
				case '5': {
					sound->pause();
				} break;
				case '6': {
					sound->stop();
				} break;
				case '7': {
					sound->setLooping(!sound->isLooping());
				} break;
				default: {
					std::cerr << "Invalid option" << std::endl;
				} break;
			}
		}
		std::cout << "==== END ====" << std::endl;

		// Release resources
		sound = nullptr;
		dataSource = nullptr;
		device->removeDeviceDataListener(audioEngine.get());
		audioEngine = nullptr;
		device = nullptr;
		saudio::Context::stop();

		return 0;
	}
	catch (const std::exception& exception) {
		std::cerr << exception.what() << std::endl;

		// Release resources
		sound = nullptr;
		dataSource = nullptr;
		if (device && audioEngine) {
			device->removeDeviceDataListener(audioEngine.get());
		}
		audioEngine = nullptr;
		device = nullptr;
		saudio::Context::stop();

		return -1;
	}

}
