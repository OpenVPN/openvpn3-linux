//  OpenVPN 3 Linux client -- Next generation OpenVPN client
//
//  SPDX-License-Identifier: AGPL-3.0-only
//
//  Copyright (C)  OpenVPN Inc <sales@openvpn.net>
//  Copyright (C)  David Sommerseth <davids@openvpn.net>
//  Copyright (C)  Lev Stipakov <lev@openvpn.net>
//  Copyright (C)  John Eismeier <john.eismeier@gmail.com>
//

/**
 * @file   request-queue-service.cpp
 *
 * @brief  Simple unit test of the RequestQueue class.  This first runs
 *         functional tests on most of the methods provided in the class.
 *         If that passes, a D-Bus service is activated on the session
 *         bus, which can be tested by request-queue-client1 and
 *         request-queue-client2.
 */

#include <exception>
#include <fmt/compile.h>
#include <fmt/format.h>
#include <fmt/os.h>
#include <fmt/printf.h>
#include <glib-unix.h>
#include <gdbuspp/connection.hpp>
#include <gdbuspp/object/base.hpp>
#include <gdbuspp/service.hpp>
#include <memory>
#include <mutex>

#include "build-config.h"

#include "common/requiresqueue.hpp"
#include "common/utils.hpp"


/**
 *  An extended RequiresQueue class which adds a few debug features
 *  to inspect the contents of the RequiresQueue data.
 */
class RequiresQueueDebug : public RequiresQueue
{
  public:
    using Ptr = std::shared_ptr<RequiresQueueDebug>;

    [[nodiscard]] static RequiresQueueDebug::Ptr Create()
    {
        return RequiresQueueDebug::Ptr(new RequiresQueueDebug());
    }


    /**
     *  Dumps the current active queue to stdout
     */
    void _DumpStdout()
    {
        _DumpQueue(stdout);
    }


    /**
     *  Dumps all the RequiresSlot items of a current RequiresQueue to the
     *  provided output destination
     *
     *  @param logdst   Output FILE* where to put the dump
     */
    void _DumpQueue(FILE *logdst)
    {
        for (auto &e : slots)
        {
            fmt::print(logdst, FMT_COMPILE("          Id: {}\n"
                                           "         Key: {}\n"
                                           "        Type: [{}] {:s}\n"
                                           "       Group: [{}] {:s}\n"
                                           "       Value: '{}'\n"
                                           " Description: '{}'\n"
                                           "Hidden input: {}\n"
                                           "    Provided: {}\n"
                                           "-----------------------------------------------------\n"),
                       e.id,
                       e.name,
                       e.type,
                       e.type,
                       e.group,
                       e.group,
                       e.value,
                       e.user_description,
                       e.hidden_input,
                       e.provided);
        }
    }


    /**
     *  Get access to all the RequiresSlot items
     *
     * @return const std::vector<struct RequiresSlot>
     */
    const std::vector<struct RequiresSlot> DumpSlots() const
    {
        return slots;
    }

  private:
    RequiresQueueDebug()
        : RequiresQueue()
    {
    }
};


class ReqQueueMain : public DBus::Object::Base
{
  public:
    using Ptr = std::shared_ptr<ReqQueueMain>;

    ReqQueueMain(DBus::Connection::Ptr conn,
                 const std::string &path,
                 const std::string &interface,
                 FILE *log_)
        : DBus::Object::Base(path, interface),
          dbuscon(conn), log(log_)
    {
        queue = RequiresQueueDebug::Create();
        queue->QueueSetup(this,
                          "t_QueueCheckTypeGroup",
                          "t_QueueFetch",
                          "t_QueueCheck",
                          "t_ProvideResponse");
        queue->AddCallback(
            RequiresQueue::CallbackType::CHECK_TYPE_GROUP,
            [this]()
            {
                this->cb_counters[RequiresQueue::CallbackType::CHECK_TYPE_GROUP]++;
            });
        queue->AddCallback(
            RequiresQueue::CallbackType::QUEUE_CHECK,
            [this]()
            {
                this->cb_counters[RequiresQueue::CallbackType::QUEUE_CHECK]++;
            });
        queue->AddCallback(
            RequiresQueue::CallbackType::QUEUE_FETCH,
            [this]()
            {
                this->cb_counters[RequiresQueue::CallbackType::QUEUE_FETCH]++;
            });
        queue->AddCallback(
            RequiresQueue::CallbackType::PROVIDE_RESPONSE,
            [this]()
            {
                this->cb_counters[RequiresQueue::CallbackType::PROVIDE_RESPONSE]++;
            });

        init();

        AddMethod("ServerDumpResponse",
                  [this](DBus::Object::Method::Arguments::Ptr args)
                  {
                      std::lock_guard<std::mutex> lg(init_mtx);
                      queue->_DumpQueue(log);
                      args->SetMethodReturn(nullptr);
                  });

        AddMethod("Init",
                  [this](DBus::Object::Method::Arguments::Ptr args)
                  {
                      this->init();
                      args->SetMethodReturn(nullptr);
                  });

        auto validate = AddMethod("Validate",
                                  [this](DBus::Object::Method::Arguments::Ptr args)
                                  {
                                      auto r = this->Validate(args->GetMethodParameters());
                                      args->SetMethodReturn(r);
                                  });
        validate->AddInput("response_prefix", "s");
        validate->AddInput("iteration", "u");
        validate->AddOutput("result", "b");
    }

    ~ReqQueueMain() noexcept
    {

        fmt::print(log, FMT_COMPILE("------------------\n"
                                    "Callback statistics:\n"
                                    "t_QueueCheckTypeGroup called: {}\n"
                                    "t_QueueFetch called:          {}\n"
                                    "t_QueueCheck called:          {}\n"
                                    "t_ProvideResponse called:     {}\n"),
                   cb_counters[RequiresQueue::CallbackType::CHECK_TYPE_GROUP],
                   cb_counters[RequiresQueue::CallbackType::QUEUE_FETCH],
                   cb_counters[RequiresQueue::CallbackType::QUEUE_CHECK],
                   cb_counters[RequiresQueue::CallbackType::PROVIDE_RESPONSE]);
    }


    bool Authorize(const DBus::Authz::Request::Ptr request) override
    {
        fmt::print(log, FMT_COMPILE("Authorize: {}\n"), request->str());
        return true;
    }


  private:
    DBus::Connection::Ptr dbuscon{nullptr};
    FILE *log = nullptr;
    RequiresQueueDebug::Ptr queue{nullptr};
    std::mutex init_mtx;
    std::map<RequiresQueue::CallbackType, uint64_t> cb_counters{};

    void init()
    {
        std::lock_guard<std::mutex> lg(init_mtx);

        queue->ClearAll();
        queue->RequireAdd(ClientAttentionType::CREDENTIALS,
                          ClientAttentionGroup::PK_PASSPHRASE,
                          "pk_passphrase",
                          "Test private key passphrase",
                          true);

        queue->RequireAdd(ClientAttentionType::CREDENTIALS,
                          ClientAttentionGroup::USER_PASSWORD,
                          "username",
                          "Test Auth User name",
                          false);

        queue->RequireAdd(ClientAttentionType::CREDENTIALS,
                          ClientAttentionGroup::USER_PASSWORD,
                          "password",
                          "Test Auth Password",
                          true);

        queue->RequireAdd(ClientAttentionType::CREDENTIALS,
                          ClientAttentionGroup::CHALLENGE_DYNAMIC,
                          "dynamic_challenge",
                          "Test Dynamic Challenge",
                          true);

        queue->RequireAdd(ClientAttentionType::CREDENTIALS,
                          ClientAttentionGroup::CHALLENGE_STATIC,
                          "static_challenge",
                          "Test Static Challenge",
                          true);

        queue->RequireAdd(ClientAttentionType::CREDENTIALS,
                          ClientAttentionGroup::CHALLENGE_AUTH_PENDING,
                          "auth_pending",
                          "Pending Auth Challenge",
                          false);
    }


    GVariant *Validate(GVariant *param)
    {
        glib2::Utils::checkParams(__func__, param, "(su)", 2);
        std::string resp_prefix{glib2::Value::Extract<std::string>(param, 0)};
        uint32_t iteration{glib2::Value::Extract<uint32_t>(param, 1)};

        bool result = true;
        for (const auto &slot : queue->DumpSlots())
        {
            std::string match_val = fmt::format(FMT_COMPILE("{}{}_{}"),
                                                resp_prefix,
                                                slot.name,
                                                (iteration + slot.id));
            if ((slot.provided && match_val != slot.value))
            {
                result = false;
                std::string err = fmt::format(FMT_COMPILE("FAILED: [{}] name='{}', value='{}', expected='{}'\n"),
                                              slot.id,
                                              slot.name,
                                              slot.value,
                                              match_val);
                fmt::print(log, FMT_COMPILE("{}"), err);
                fmt::print(stderr, FMT_COMPILE("{}"), err);
            }
            else if (!slot.provided)
            {
                result = false;
                std::string err = fmt::format(FMT_COMPILE("FAILED: [{}] name='{}' -- not provided\n"),
                                              slot.id,
                                              slot.name);
                fmt::print(log, FMT_COMPILE("{}"), err);
                fmt::print(stderr, FMT_COMPILE("{}"), err);
            }
            else
            {
                fmt::print(log,
                           FMT_COMPILE("Passed: [{}] name='{}', value='{}'\n"),
                           slot.id,
                           slot.name,
                           slot.value);
            }
        }
        return glib2::Value::Create(result);
    }
};



class ReqQueueService : public DBus::Service
{
  public:
    ReqQueueService(DBus::Connection::Ptr conn)
        : DBus::Service(conn, "net.openvpn.v3.tests.requiresqueue")
    {
    }

    void BusNameAcquired(const std::string &busname) override
    {
    }

    void BusNameLost(const std::string &busname) override
    {
        fmt::print(stderr, FMT_COMPILE("Lost the bus name: '{}'\n"), busname);
        DBus::Service::Stop();
    }
};



void selftest(FILE *log)
{
    try
    {

        RequiresQueue::Ptr queue = RequiresQueue::Create();

        queue->RequireAdd(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::PK_PASSPHRASE, "pk_passphrase", "Selftest Private key passphrase", true);
        queue->RequireAdd(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::USER_PASSWORD, "username", "Selftest Auth User name", false);
        queue->RequireAdd(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::USER_PASSWORD, "password", "Selftest Auth Password", true);
        queue->RequireAdd(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::CHALLENGE_DYNAMIC, "dynamic_challenge", "Selftest Dynamic Challenge", true);
        queue->RequireAdd(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::CHALLENGE_STATIC, "static_challenge", "Selftest static Challenge", true);
        queue->RequireAdd(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::CHALLENGE_AUTH_PENDING, "auth_pending", "Selftest Pending Auth", false);


        // Test QueueCheckTypeGroup()
        for (const auto &tygr : queue->QueueCheckTypeGroup())
        {
            ClientAttentionType t;
            ClientAttentionGroup g;
            std::tie(t, g) = tygr;

            fmt::print(log,
                       FMT_COMPILE("-- Request - type [{}] {:s}, group [{}] {:s}\n"),
                       t,
                       t,
                       g,
                       g);

            // Test QueueCheck once we have the type and group values
            unsigned int ti = (unsigned int)t;
            unsigned int gi = (unsigned int)g;

            for (const auto &id : queue->QueueCheck(t, g))
            {
                fmt::print(log, FMT_COMPILE("   id: {}\n"), id);

                // ... provide some test data
                std::string gen_value = fmt::format(FMT_COMPILE("selftest_value{}"),
                                                    ((ti * 100) + (gi * 10) + id));
                queue->UpdateEntry(t, g, id, gen_value);

                // ... retrieve it and compare
                std::string chk_value = queue->GetResponse(t, g, id);
                if (chk_value != gen_value)
                {
                    throw std::runtime_error(fmt::format(
                        FMT_COMPILE("Failed comparing generated value '{}' with retrieved value '{}'"),
                        gen_value,
                        chk_value));
                }
                else
                {
                    fmt::print(log,
                               FMT_COMPILE("{}, {}, {} check.  Value: '{}'\n"),
                               ti,
                               gi,
                               id,
                               chk_value);
                }
            }
        }

        // Check retrieving values via variable names
        fmt::print(log, FMT_COMPILE("GetResponse('pk_passphrase') = '{}'\n"
                                    "GetResponse('username') = '{}'\n"
                                    "GetResponse('password') = '{}'\n"
                                    "GetResponse('dynamic_challenge') = '{}'\n"
                                    "GetResponse('static_challenge') = '{}'\n"
                                    "GetResponse('auth_pending') = '{}'\n"),
                   queue->GetResponse(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::PK_PASSPHRASE, "pk_passphrase"),
                   queue->GetResponse(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::USER_PASSWORD, "username"),
                   queue->GetResponse(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::USER_PASSWORD, "password"),
                   queue->GetResponse(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::CHALLENGE_DYNAMIC, "dynamic_challenge"),
                   queue->GetResponse(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::CHALLENGE_STATIC, "static_challenge"),
                   queue->GetResponse(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::CHALLENGE_AUTH_PENDING, "auth_pending"));

        // Checking some out-of-bounds variables
        try
        {
            queue->GetResponse(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::USER_PASSWORD, 99);
            throw std::runtime_error("Did not fail when calling GetResponse(CREDENTIALS, USER_PASSWORD, 99)");
        }
        catch (const RequiresQueueException &excp)
        {
            fmt::print(log, FMT_COMPILE("Passed GetResponse(CREDENTIALS, USER_PASSWORD, 99) out-of-boundary check\n"
                                        "     Exception caught: {}\n"),
                       excp.what());
        }

        try
        {
            queue->GetResponse(ClientAttentionType::CREDENTIALS, ClientAttentionGroup::USER_PASSWORD, "this_variable_name_does_not_exist");
            throw std::runtime_error("Did not fail when calling GetResponse(CREDENTIALS, USER_PASSWORD, 'this_variable_name_does_not_exist')");
        }
        catch (const RequiresQueueException &excp)
        {
            fmt::print(log, FMT_COMPILE("Passed GetResponse(CREDENTIALS, USER_PASSWORD, '...') unknown variable check\n"
                                        "     Exception caught: {}"),
                       excp.what());
        }
    }
    catch (const std::exception &excp)
    {
        fmt::print(log, FMT_COMPILE("** EXCEPTION: {}\n"), excp.what());
        fmt::print(stderr, FMT_COMPILE("** EXCEPTION:{}\n"), excp.what());
        exit(2);
    }
}



int main(int argc, char **argv)
{
    fmt::buffered_file log_file;
    FILE *log = stdout;
    if (argc == 2)
    {
        log_file = fmt::buffered_file(argv[1], "a");
        log = log_file.get();
    }


    // Simple local method tests, before we enable the D-Bus tests
    fmt::print(log, "** Internal API tests\n");
    selftest(log);

    // D-Bus tests
    fmt::print(log, "\n** Starting D-Bus server\n");
    auto conn = DBus::Connection::Create(DBus::BusType::SESSION);
    auto service = DBus::Service::Create<ReqQueueService>(conn);
    service->CreateServiceHandler<ReqQueueMain>(conn,
                                                "/net/openvpn/v3/tests/features/requiresqueue",
                                                "net.openvpn.v3.tests.requiresqueue",
                                                log);
    service->Run();
    return 0;
}
