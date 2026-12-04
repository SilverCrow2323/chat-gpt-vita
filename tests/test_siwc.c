#include "../native/auth/siwc.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    char url[8192];
    siwc_authorize_params_t p = {
        "dynamic_agent_client", "ChatGPT Vita", "urn:uuid:11111111-2222-4333-8444-555555555555",
        "http://127.0.0.1:1455/auth/callback", "state-123", "nonce-456", "pkce_challenge",
        NULL, NULL
    };
    assert(siwc_build_authorize_url(url, sizeof(url), &p) == 0);
    assert(strstr(url, "client_id=dynamic_agent_client"));
    assert(strstr(url, "agent_name_hint=ChatGPT%20Vita"));
    assert(strstr(url, "code_challenge_method=S256"));
    assert(strstr(url, "chatgpt.tokens.use.direct"));
    assert(strstr(url, "redirect_uri=http%3A%2F%2F127.0.0.1%3A1455%2Fauth%2Fcallback"));

    siwc_callback_t cb;
    assert(siwc_parse_callback("http://127.0.0.1:1455/auth/callback?code=abc%2B123&state=state-123&client_id=oaiapp_test&scope=openid+chatgpt.tokens.use.direct", &cb) == 0);
    assert(strcmp(cb.code, "abc+123") == 0);
    assert(strcmp(cb.client_id, "oaiapp_test") == 0);
    assert(siwc_validate_state("state-123", cb.state));
    assert(siwc_has_plan_usage_scope(cb.scope));
    assert(!siwc_has_plan_usage_scope("openid profile email"));
    assert(siwc_parse_callback("?state=x&state=y&code=z", &cb) != 0);
    assert(!siwc_validate_state("expected", "attacker"));
    assert(siwc_parse_callback("http://127.0.0.1:1455/auth/callback?code=abc%2B123&state=state-123&client_id=oaiapp_test&scope=openid+chatgpt.tokens.use.direct", &cb) == 0);
    char issued[SIWC_MAX_VALUE], form[8192];
    assert(siwc_validate_callback(&cb, "state-123", 1, NULL, issued, sizeof(issued)) == SIWC_CALLBACK_OK);
    assert(strcmp(issued, "oaiapp_test") == 0);
    assert(siwc_validate_callback(&cb, "wrong-state", 1, NULL, issued, sizeof(issued)) == SIWC_CALLBACK_INVALID);
    assert(siwc_validate_callback(&cb, "state-123", 0, "oaiapp_test", issued, sizeof(issued)) == SIWC_CALLBACK_OK);
    assert(siwc_build_token_form(form, sizeof(form), "oaiapp_test", "abc+123", "verifier_123", "http://127.0.0.1:1455/auth/callback") > 0);
    assert(strstr(form, "grant_type=authorization_code"));
    assert(strstr(form, "code=abc%2B123"));
    assert(strstr(form, "code_verifier=verifier_123"));
    assert(strstr(form, "resource=https://api.openai.com/v1"));
    assert(siwc_build_refresh_form(form, sizeof(form), "oaiapp_test", "refresh+token/123") > 0);
    assert(strstr(form, "grant_type=refresh_token"));
    assert(strstr(form, "refresh_token=refresh%2Btoken%2F123"));
    p.redirect_uri = "http://localhost:1455/auth/callback";
    assert(siwc_build_authorize_url(url, sizeof(url), &p) != 0);
    puts("SIWC protocol core tests passed");
    return 0;
}
