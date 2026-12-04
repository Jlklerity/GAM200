// What Jenkins runs for main and for every pull request to main (work-in-progress branches are not built).
// A first pipeline: build the project and run its tests on Linux. Every step is a command you can run yourself.

pipeline {
    agent { label 'linux' }

    options {
        timeout(time: 90, unit: 'MINUTES')
        // A newer push to the same pull request replaces a build that is still running.
        disableConcurrentBuilds(abortPrevious: true)
        buildDiscarder(logRotator(daysToKeepStr: '60'))
    }

    // Value: 0 - minute, 3 - Hour, * - Day(Every Day), * - Month(Every Month), * - Weekday(Every day of the week)
    triggers {
        cron('0 3 * * *')
    }

    // For deleting the existing build directory and rebuilding from scratch.
    parameters {
        booleanParam(
            name: 'CLEAN_BUILD',
            defaultValue: false,
            description: 'Delete the existing build directory and rebuild from scratch.'
        )
    }

    environment {
        // The VM has 2 cores, shared with your servers.
        CMAKE_BUILD_PARALLEL_LEVEL = '2'
        CTEST_OUTPUT_ON_FAILURE = '1'
    }

    stages {

        stage('Build') {
            steps {
                script {
                    // Detect whether this build was started by the scheduled trigger.
                    def scheduledBuild = !currentBuild.getBuildCauses(
                        'hudson.triggers.TimerTrigger$TimerTrigger'
                    ).isEmpty()

                    if (params.CLEAN_BUILD || scheduledBuild) {
                        echo 'Performing a clean build...'
                        sh 'rm -rf build/debug build/asan web third_party'
                    } 
                    else {
                        echo 'Performing an incremental build...'

                        // Remove the stale stb FetchContent checkout to prevent Git rebase conflicts.
			            sh 'rm -rf build/debug/_deps/stb-src build/debug/_deps/stb-subbuild build/debug/_deps/stb-build'
                    }
                }

                sh 'cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON'
                sh 'cmake --build build/debug'
            }
        }

        stage('Test') {
            steps {
                sh 'cd build/debug && ctest --output-on-failure --output-junit ctest-junit.xml'
            }
        }

        // The same tests again with AddressSanitizer, LeakSanitizer and UndefinedBehaviorSanitizer, so a
        // memory error, a leak or undefined behaviour fails the build.
        stage('Sanitizers') {
            steps {
                // Remove the stale stb FetchContent checkout, as in the Build stage.
                sh 'rm -rf build/asan/_deps/stb-src build/asan/_deps/stb-subbuild build/asan/_deps/stb-build'
                sh 'cmake -S . -B build/asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=ON -DCMAKE_CXX_FLAGS="-fsanitize=undefined -fno-sanitize-recover=undefined"'
                sh 'cmake --build build/asan --target UnitTests'
                sh 'cd build/asan && ctest --output-on-failure --output-junit ctest-junit.xml'
            }
        }

        stage('Clang-Tidy') {
            steps {
                sh '''
                    find Engine Game -type f \\( -name '*.cpp' -o -name '*.c' \\) \
                    | xargs -P 2 -n 1 clang-tidy -p build/debug
                '''
            }
        }

        stage('Build Web') {
            steps {
                sh 'chmod +x build_web.sh'
                sh './build_web.sh'
            }
        }

    }

    post {
        always {
            // The test results, so Jenkins shows which test failed and keeps a history.
            junit allowEmptyResults: true, testResults: 'build/*/ctest-junit.xml'
        }
        success {
            // Package the WebGL build so team members can download and test PR builds.
            archiveArtifacts artifacts: 'web/**', fingerprint: true, onlyIfSuccessful: true
        }
    }
}