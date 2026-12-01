<?php

namespace App\Http\Controllers;

use Illuminate\Http\Request;
use Illuminate\Support\Facades\Http;
use Illuminate\Support\Facades\Log;

class ApiController extends Controller
{
    public function getData(Request $request)
    {
        $accessToken = $request->bearerToken();

        if (!$accessToken) {
            return response()->json(['error' => 'Unauthorized'], 401);
        }

        try {
            $response = Http::withHeaders([
                'Authorization' => 'Bearer ' . $accessToken,
            ])->get('https://api.example.com/data');

            if ($response->successful()) {
                return response()->json($response->json());
            } else {
                Log::error('API request failed', ['status' => $response->status(), 'body' => $response->body()]);
                return response()->json(['error' => 'Failed to fetch data from API'], 500);
            }
        } catch (\Exception $e) {
            Log::error('API request exception', ['message' => $e->getMessage()]);
            return response()->json(['error' => 'An error occurred while fetching data'], 500);
        }
    }

    public function refreshToken(Request $request)
    {
        $refreshToken = $request->input('refresh_token');

        if (!$refreshToken) {
            return response()->json(['error' => 'Refresh token is required'], 400);
        }

        try {
            $response = Http::asForm()->post('https://api.example.com/oauth/token', [
                'grant_type' => 'refresh_token',
                'refresh_token' => $refreshToken,
                'client_id' => env('OAUTH_CLIENT_ID'),
                'client_secret' => env('OAUTH_CLIENT_SECRET'),
            ]);

            if ($response->successful()) {
                return response()->json($response->json());
            } else {
                Log::error('Token refresh failed', ['status' => $response->status(), 'body' => $response->body()]);
                return response()->json(['error' => 'Failed to refresh token'], 500);
            }
        } catch (\Exception $e) {
            Log::error('Token refresh exception', ['message' => $e->getMessage()]);
            return response()->json(['error' => 'An error occurred while refreshing token'], 500);
        }
    }
}
